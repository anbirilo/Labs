#include "Common.h"
#include "EmployeeFile.h"
#include "Synchronization.h"
#include <iostream>
#include <vector>
#include <cstring>

std::string filename;
MapIndexesOfEmployees employeeIndex;
RecordLock* locks = nullptr;

enum class Mode { 
    None,
    Reading,
    Writing
};

HANDLE createPipe() {
    return CreateNamedPipeA(PIPE_NAME, PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT, PIPE_UNLIMITED_INSTANCES, 4096, 4096, 0, NULL);
}

void releaseRecord(Mode& mode, std::size_t position) {
    if (mode == Mode::Reading) {
        locks[position].unlockRead();
    }
    else if (mode == Mode::Writing) {
        locks[position].unlockWrite();
    }

    mode = Mode::None;
}

template<typename T>
void handleClient(T pipe) {
    Mode mode = Mode::None;
    std::size_t position = 0;
    int currentId = 0;

    Request request{};

    while (receiveData(pipe, request)) {
        Response response{};
        response.status = Status::Ok;

        try {
            switch (request.command) {
                case Command::Read:
                case Command::Modify: {
                    if (mode != Mode::None) {
                        response.status = Status::Error;
                        break;
                    }

                    if (!employeeIndex.contains(request.id)) {
                        response.status = Status::NotFound;
                        break;
                    }

                    position = employeeIndex.at(request.id);
                    currentId = request.id;

                    if (request.command == Command::Read) {
                        locks[position].lockRead();
                        mode = Mode::Reading;
                    }
                    else {
                        locks[position].lockWrite();
                        mode = Mode::Writing;
                    }

                    response.data = readEmployee(filename, position);
                    break;
                }

                case Command::Save: {
                    if (mode != Mode::Writing || request.id != currentId) {
                        response.status = Status::Error;
                        break;
                    }

                    if (request.data.id != currentId ||
                        std::memchr(request.data.name, '\0', sizeof(request.data.name)) == nullptr) {
                        response.status = Status::Error;
                        break;
                    }

                    writeEmployee(filename, position, request.data);
                    break;
                }

                case Command::Release: {
                    if (mode == Mode::None) {
                        response.status = Status::Error;
                        break;
                    }

                    releaseRecord(mode, position);
                    break;
                }

                case Command::Exit: {
                    releaseRecord(mode, position);
                    break;
                }

                default: {
                    response.status = Status::Error;
                    break;
                }
            }
        }
        catch (const std::exception&) {
            releaseRecord(mode, position);
            response.status = Status::Error;
        }

        if (!sendData(pipe, response)) {
            break;
        }

        if (request.command == Command::Exit) {
            break;
        }
    }

    releaseRecord(mode, position);
}

HANDLE startClient() {
    STARTUPINFOA si{};
    PROCESS_INFORMATION pi{};

    si.cb = sizeof(si);

    std::vector<char> executablePath(32768);
    DWORD pathLength = GetModuleFileNameA(NULL, executablePath.data(), static_cast<DWORD>(executablePath.size()));

    if (pathLength == 0 || pathLength >= executablePath.size()) {
        throw std::runtime_error("Cannot find server executable path");
    }

    std::string clientPath(executablePath.data(), pathLength);
    std::size_t separator = clientPath.find_last_of("\\/");

    if (separator == std::string::npos) {
        throw std::runtime_error("Cannot find client executable path");
    }

    clientPath.resize(separator + 1);
    clientPath += "Client.exe";
    std::string commandLine = "\"" + clientPath + "\"";

    if (!CreateProcessA(NULL, commandLine.data(), NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
        throw std::runtime_error("Cannot create client process");
    }

    CloseHandle(pi.hThread);

    return pi.hProcess;
}

DWORD WINAPI clientThread(LPVOID parameter) {
    HANDLE pipe = static_cast<HANDLE>(parameter);

    handleClient(pipe);

    FlushFileBuffers(pipe);
    DisconnectNamedPipe(pipe);
    CloseHandle(pipe);

    return 0;
}

bool connectClient(HANDLE pipe) {
    if (ConnectNamedPipe(pipe, NULL)) {
        return true;
    }

    DWORD error = GetLastError();

    if (error == ERROR_PIPE_CONNECTED) {
        return true;
    }

    std::cerr << "ConnectNamedPipe error: " << error << std::endl;

    return false;
}

SOCKET createTcpServer() {
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (serverSocket == INVALID_SOCKET) {
        throw std::runtime_error("Cannot create socket");
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(TCP_PORT);

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
        closesocket(serverSocket);
        throw std::runtime_error("Cannot bind socket");
    }

    if (listen(serverSocket, 1) == SOCKET_ERROR) {
        closesocket(serverSocket);
        throw std::runtime_error("Cannot listen on socket");
    }

    return serverSocket;
}

void serveTcpClient() {
    WSADATA wsaData{};

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw std::runtime_error("Cannot initialize Winsock");
    }

    SOCKET serverSocket;

    try {
        serverSocket = createTcpServer();
    }
    catch (...) {
        WSACleanup();
        throw;
    }

    std::cout << "Waiting for TCP client on port " << TCP_PORT << std::endl;

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        closesocket(serverSocket);
        WSACleanup();
        throw std::runtime_error("Cannot accept client");
    }

    std::cout << "TCP client connected" << std::endl;

    handleClient(clientSocket);

    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    std::cout << "TCP client disconnected\n";
}

int main() {
    std::vector<HANDLE> processes;
    std::vector<HANDLE> threads;

    int result = 0;

    try {
        int count;

        std::cout << "Filename: ";
        std::cin >> filename;

        std::cout << "Employee count: ";
        std::cin >> count;

        if (!std::cin || count <= 0) {
            return 1;
        }

        employeeIndex = createEmployeeFile(filename, count);

        locks = new RecordLock[count];

        std::cout << "\nInitial file:\n";
        printEmployeeFile(filename);

        int mode;

        std::cout << "\n1. Local mode\n";
        std::cout << "2. Network mode\n";
        std::cout << "Choose mode: ";
        std::cin >> mode;

        if (!std::cin || (mode != 1 && mode != 2)) {
            throw std::runtime_error("Invalid mode");
        }

        if (mode == 2) {
            serveTcpClient();
        }
        else {
            int clientCount;

            std::cout << "Client count: ";
            std::cin >> clientCount;

            if (!std::cin || clientCount <= 0) {
                throw std::runtime_error("Invalid client count");
            }

            processes.reserve(clientCount);
            threads.reserve(clientCount);

            for (int i = 0; i < clientCount; ++i) {
                HANDLE pipe = createPipe();

                if (pipe == INVALID_HANDLE_VALUE) {
                    throw std::runtime_error("Cannot create pipe");
                }

                HANDLE process;

                try {
                    process = startClient();
                }
                catch (...) {
                    CloseHandle(pipe);
                    throw;
                }

                if (!connectClient(pipe)) {
                    CloseHandle(pipe);

                    TerminateProcess(process, 1);
                    WaitForSingleObject(process, INFINITE);
                    CloseHandle(process);

                    throw std::runtime_error("Cannot connect client");
                }

                HANDLE thread = CreateThread(NULL, 0, clientThread, pipe, 0, NULL);

                if (thread == NULL) {
                    DisconnectNamedPipe(pipe);
                    CloseHandle(pipe);

                    TerminateProcess(process, 1);
                    WaitForSingleObject(process, INFINITE);
                    CloseHandle(process);

                    throw std::runtime_error("Cannot create thread");
                }

                processes.push_back(process);
                threads.push_back(thread);
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        result = 1;
    }

    for (HANDLE process : processes) {
        WaitForSingleObject(process, INFINITE);
        CloseHandle(process);
    }

    for (HANDLE thread : threads) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }

    if (result == 0) {
        try {
            std::cout << "\nFinal file:\n";
            printEmployeeFile(filename);
        }
        catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            result = 1;
        }
    }

    delete[] locks;

    if (result == 0) {
        std::cout << "\nEnter 0 to finish server: ";

        int command;

        while (std::cin >> command && command != 0) {
            std::cout << "Enter 0 to finish server: ";
        }
    }

    return result;
}