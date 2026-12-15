#include "Common.h"
#include <iostream>
#include <string>
#include <cstring>
#include <limits>

HANDLE connectToServer() {
    if (!WaitNamedPipeA(PIPE_NAME, 5000)) {
        std::cerr << "WaitNamedPipe error: " << GetLastError() << '\n';
        return INVALID_HANDLE_VALUE;
    }

    HANDLE pipe = CreateFileA(PIPE_NAME, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (pipe == INVALID_HANDLE_VALUE) {
        std::cerr << "CreateFile error: " << GetLastError() << '\n';
    }

    return pipe;
}

SOCKET connectToTcpServer(const std::string& serverIp) {
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (sock == INVALID_SOCKET) {
        std::cerr << "Socket error: " << WSAGetLastError() << '\n';
        return INVALID_SOCKET;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(TCP_PORT);

    if (inet_pton(AF_INET, serverIp.c_str(), &address.sin_addr) != 1) {
        std::cerr << "Invalid IP address\n";
        closesocket(sock);
        return INVALID_SOCKET;
    }

    if (connect(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "Connect error: " << WSAGetLastError() << '\n';
        closesocket(sock);
        return INVALID_SOCKET;
    }

    return sock;
}

template <typename T>
bool exchange(T pipe, const Request& request, Response& response) { 
    if (!sendData(pipe, request)) {
        std::cerr << "Cannot send request\n";
        return false;
    }

    if (!receiveData(pipe, response)) {
        std::cerr << "Cannot receive response\n";
        return false;
    }

    return true;
}

void printStatus(Status status) {
    switch (status) {
        case Status::Ok:
            std::cout << "Operation completed\n";
            break;

        case Status::NotFound:
            std::cout << "Employee not found\n";
            break;

        case Status::Error:
            std::cout << "Operation failed\n";
            break;

        default:
            std::cout << "Unknown status\n";
            break;
    }
}


template <typename T>
bool releaseEmployee(T pipe) {
    Request request{};
    request.command = Command::Release;

    Response response{};

    if (!exchange(pipe, request, response)) {
        return false;
    }

    if (response.status != Status::Ok) {
        printStatus(response.status);
        return false;
    }

    return true;
}

template <typename T>
bool readRecord(T pipe, int id) {
    Request request{};
    request.command = Command::Read;
    request.id = id;

    Response response{};

    if (!exchange(pipe, request, response)) {
        return false;
    }

    if (response.status != Status::Ok) {
        printStatus(response.status);
        return true;
    }

    printEmployee(response.data);

    std::cout << "Press Enter to release employee...";
    std::cin.get();

    return releaseEmployee(pipe);
}

template <typename T>
bool modifyRecord(T pipe, int id) {
    Request request{};
    request.command = Command::Modify;
    request.id = id;

    Response response{};

    if (!exchange(pipe, request, response)) {
        return false;
    }

    if (response.status != Status::Ok) {
        printStatus(response.status);
        return true;
    }

    std::cout << "Current employee:\n";
    printEmployee(response.data);

    employee emp = response.data;

    std::string name;

    do {
        std::cout << "New name: ";
        std::cin >> name;

        if (name.size() >= sizeof(emp.name)) {
            std::cout << "Name is too long\n";
        }
    } while (name.size() >= sizeof(emp.name) && std::cin);

    if (!std::cin) {
        return false;
    }

    std::memset(emp.name, 0, sizeof(emp.name));
    std::memcpy(emp.name, name.c_str(), name.size());

    std::cout << "New hours: ";
    std::cin >> emp.hours;

    if (!std::cin) {
        return false;
    }

    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');

    request.command = Command::Save;
    request.data = emp;

    if (!exchange(pipe, request, response)) {
        return false;
    }

    printStatus(response.status);

    std::cout << "Press Enter to release employee...";
    std::cin.get();

    return releaseEmployee(pipe);
}

template <typename T>
bool exitClient(T pipe) {
    Request request{};
    request.command = Command::Exit;

    Response response{};

    if (!exchange(pipe, request, response)) {
        return false;
    }

    return response.status == Status::Ok;
}

template<typename T>
int runClient(T pipe) {
    int result = 0;

    while (true) {
        int choice;

        std::cout << "\n1. Read employee\n";
        std::cout << "2. Modify employee\n";
        std::cout << "0. Exit\n";
        std::cout << "Choose operation: ";

        std::cin >> choice;

        if (!std::cin) {
            result = 1;
            break;
        }

        if (choice == 0) {
            if (!exitClient(pipe)) {
                result = 1;
            }

            break;
        }

        if (choice != 1 && choice != 2) {
            std::cout << "Invalid operation\n";
            continue;
        }

        int id;

        std::cout << "Employee ID: ";
        std::cin >> id;

        if (!std::cin) {
            result = 1;
            break;
        }

        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');

        bool success;

        if (choice == 1) {
            success = readRecord(pipe, id);
        }
        else {
            success = modifyRecord(pipe, id);
        }

        if (!success) {
            result = 1;
            break;
        }
    }

    return result;
}


int runTcpClient(const std::string& serverIp) {
    WSADATA wsaData{};

    int error = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (error != 0) {
        std::cerr << "Winsock initialization error: " << error << '\n';
        return 1;
    }

    std::cout << "Connecting to " << serverIp << ":" << TCP_PORT << '\n';

    SOCKET sock = connectToTcpServer(serverIp);

    if (sock == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    std::cout << "Connected to TCP server\n";

    int result = runClient(sock);

    closesocket(sock);
    WSACleanup();

    return result;
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        return runTcpClient(argv[1]);
    }

    HANDLE pipe = connectToServer();

    if (pipe == INVALID_HANDLE_VALUE) {
        std::cerr << "Cannot connect to server\n";
        return 1;
    }

    std::cout << "Connected to server\n";

    int result = runClient(pipe);

    CloseHandle(pipe);

    return result;
}