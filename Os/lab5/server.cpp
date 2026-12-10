

#include "common.h"
#include "rwlock.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

std::mutex g_consoleMutex;

void logLine(const std::string& text) {
    std::lock_guard<std::mutex> lock(g_consoleMutex);
    std::cout << text << std::endl;
}

void trim(std::string& text) {
    while (!text.empty() &&
           std::isspace(static_cast<unsigned char>(text.back()))) {
        text.pop_back();
    }
    std::size_t begin = 0;
    while (begin < text.size() &&
           std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    text.erase(0, begin);
}

bool readLine(const std::string& prompt, std::string& value) {
    {
        std::lock_guard<std::mutex> lock(g_consoleMutex);
        std::cout << prompt;
        std::cout.flush();
    }
    if (!std::getline(std::cin, value)) {
        return false;
    }
    trim(value);
    return true;
}

bool readInt(const std::string& prompt, int& value, int minimum, int maximum) {
    for (;;) {
        std::string text;
        if (!readLine(prompt, text)) {
            return false;
        }
        try {
            std::size_t processed = 0;
            long long parsed = std::stoll(text, &processed);
            if (processed == text.size() && parsed >= minimum &&
                parsed <= maximum) {
                value = static_cast<int>(parsed);
                return true;
            }
        } catch (const std::exception&) {
            // Fall through to the error message below.
        }
        std::lock_guard<std::mutex> lock(g_consoleMutex);
        std::cout << "Invalid value. Expected an integer in the range ["
                  << minimum << "; " << maximum << "]." << std::endl;
    }
}

bool readDouble(const std::string& prompt, double& value, double minimum,
                double maximum) {
    for (;;) {
        std::string text;
        if (!readLine(prompt, text)) {
            return false;
        }
        try {
            std::size_t processed = 0;
            double parsed = std::stod(text, &processed);
            if (processed == text.size() && std::isfinite(parsed) &&
                parsed >= minimum && parsed <= maximum) {
                value = parsed;
                return true;
            }
        } catch (const std::exception&) {
        }
        std::lock_guard<std::mutex> lock(g_consoleMutex);
        std::cout << "Invalid value. Expected a number in the range ["
                  << minimum << "; " << maximum << "]." << std::endl;
    }
}

bool readFileName(std::string& name) {
    for (;;) {
        if (!readLine("Binary file name: ", name)) {
            return false;
        }
        if (!name.empty()) {
            return true;
        }
        std::lock_guard<std::mutex> lock(g_consoleMutex);
        std::cout << "The file name cannot be empty." << std::endl;
    }
}

bool readEmployeeName(const std::string& prompt, std::string& name) {
    for (;;) {
        if (!readLine(prompt, name)) {
            return false;
        }
        if (!name.empty() &&
            name.size() <= static_cast<std::size_t>(EMPLOYEE_NAME_MAX)) {
            return true;
        }
        std::lock_guard<std::mutex> lock(g_consoleMutex);
        std::cout << "The name must contain from 1 to " << EMPLOYEE_NAME_MAX
                  << " characters." << std::endl;
    }
}

class Database {
public:
    bool createFromConsole() {
        if (!readFileName(fileName_)) {
            return false;
        }

        int count = 0;
        if (!readInt("Number of employees: ", count, 1, 10000)) {
            return false;
        }

        std::vector<Employee> employees;
        employees.reserve(static_cast<std::size_t>(count));
        std::unordered_set<int> usedIds;

        for (int i = 0; i < count; ++i) {
            {
                std::lock_guard<std::mutex> lock(g_consoleMutex);
                std::cout << "\nEmployee #" << (i + 1) << std::endl;
            }

            int id = 0;
            std::string name;
            double hours = 0.0;

            for (;;) {
                if (!readInt("  ID: ", id, std::numeric_limits<int>::min(),
                             std::numeric_limits<int>::max())) {
                    return false;
                }
                if (usedIds.insert(id).second) {
                    break;
                }
                std::lock_guard<std::mutex> lock(g_consoleMutex);
                std::cout << "  An employee with this ID already exists. "
                             "Enter a unique ID."
                          << std::endl;
            }

            if (!readEmployeeName("  Name (max " +
                                      std::to_string(EMPLOYEE_NAME_MAX) +
                                      " chars): ",
                                  name) ||
                !readDouble("  Hours: ", hours, 0.0, 1000000.0)) {
                return false;
            }

            Employee employee{};
            employee.num = id;
            copyEmployeeName(employee, name);
            employee.hours = hours;
            employees.push_back(employee);
        }

        std::ofstream file(fileName_, std::ios::binary | std::ios::trunc);
        if (!file) {
            std::lock_guard<std::mutex> lock(g_consoleMutex);
            std::cout << "Cannot create the binary file '" << fileName_
                      << "'." << std::endl;
            return false;
        }

        for (const Employee& employee : employees) {
            file.write(reinterpret_cast<const char*>(&employee),
                       sizeof(employee));
        }
        file.close();
        if (!file) {
            std::lock_guard<std::mutex> lock(g_consoleMutex);
            std::cout << "An error occurred while writing the binary file."
                      << std::endl;
            return false;
        }

        index_.clear();
        for (std::size_t i = 0; i < employees.size(); ++i) {
            index_.emplace(employees[i].num, i);
        }
        recordLocks_.clear();
        recordLocks_.reserve(employees.size());
        for (std::size_t i = 0; i < employees.size(); ++i) {
            recordLocks_.push_back(std::make_unique<RecordRwLock>());
        }

        return true;
    }

    // Returns the record index or -1 when the key does not exist.
    int findRecord(int key) const {
        auto it = index_.find(key);
        return it == index_.end() ? -1 : static_cast<int>(it->second);
    }

    RecordRwLock& lockFor(int index) {
        return *recordLocks_[static_cast<std::size_t>(index)];
    }

    bool readRecord(int index, Employee& employee) const {
        std::lock_guard<std::mutex> lock(fileMutex_);
        std::ifstream file(fileName_, std::ios::binary);
        if (!file) {
            return false;
        }
        file.seekg(static_cast<std::streamoff>(index) *
                       static_cast<std::streamoff>(sizeof(Employee)),
                   std::ios::beg);
        file.read(reinterpret_cast<char*>(&employee), sizeof(employee));
        return static_cast<bool>(file);
    }

    bool writeRecord(int index, const Employee& employee) const {
        std::lock_guard<std::mutex> lock(fileMutex_);
        std::fstream file(fileName_,
                          std::ios::binary | std::ios::in | std::ios::out);
        if (!file) {
            return false;
        }
        file.seekp(static_cast<std::streamoff>(index) *
                       static_cast<std::streamoff>(sizeof(Employee)),
                   std::ios::beg);
        file.write(reinterpret_cast<const char*>(&employee), sizeof(employee));
        file.flush();
        return static_cast<bool>(file);
    }

    void print(const std::string& title) const {
        std::lock_guard<std::mutex> lock(fileMutex_);
        std::ifstream file(fileName_, std::ios::binary);
        std::lock_guard<std::mutex> consoleLock(g_consoleMutex);

        std::cout << "\n--- " << title << " ('" << fileName_ << "') ---\n";
        if (!file) {
            std::cout << "Cannot open the binary file." << std::endl;
            return;
        }

        std::cout << std::left << std::setw(8) << "ID" << std::setw(12)
                  << "Name" << "Hours\n";
        std::cout << std::string(34, '-') << '\n';

        Employee employee{};
        while (file.read(reinterpret_cast<char*>(&employee),
                         sizeof(employee))) {
            std::cout << std::left << std::setw(8) << employee.num
                      << std::setw(12) << employeeName(employee) << std::fixed
                      << std::setprecision(2) << employee.hours << '\n';
        }
        std::cout << std::string(34, '-') << std::endl;
    }

private:
    std::string fileName_;
    std::unordered_map<int, std::size_t> index_;
    std::vector<std::unique_ptr<RecordRwLock>> recordLocks_;
    mutable std::mutex fileMutex_;
};

enum class LockMode {
    None,
    Shared,
    Exclusive
};

void serveClient(int clientNumber, Connection& connection, Database& database) {
    logLine("[server] Client #" + std::to_string(clientNumber) +
            " connected.");

    LockMode mode = LockMode::None;
    int recordIndex = -1;

    auto releaseLock = [&]() {
        if (recordIndex < 0) {
            mode = LockMode::None;
            return;
        }
        if (mode == LockMode::Shared) {
            database.lockFor(recordIndex).unlockShared();
        } else if (mode == LockMode::Exclusive) {
            database.lockFor(recordIndex).unlockExclusive();
        }
        mode = LockMode::None;
        recordIndex = -1;
    };

    bool running = true;
    while (running) {
        Request request{};
        if (!receiveRequest(connection, request)) {
            logLine("[server] Client #" + std::to_string(clientNumber) +
                    " disconnected.");
            break;
        }

        Response response{};
        response.status = RESP_OK;

        switch (request.type) {
        case REQ_READ:
        case REQ_MODIFY: {
            if (mode != LockMode::None) {
                response.status = RESP_ERROR;
                setResponseMessage(response,
                                   "Access to a record is already held.");
                break;
            }

            const int index = database.findRecord(request.key);
            if (index < 0) {
                response.status = RESP_ERROR;
                setResponseMessage(response, "Record with this ID was not found.");
                break;
            }

            const bool exclusive = request.type == REQ_MODIFY;
            if (exclusive) {
                database.lockFor(index).lockExclusive();
            } else {
                database.lockFor(index).lockShared();
            }
            mode = exclusive ? LockMode::Exclusive : LockMode::Shared;
            recordIndex = index;

            Employee employee{};
            if (!database.readRecord(index, employee)) {
                releaseLock();
                response.status = RESP_ERROR;
                setResponseMessage(response,
                                   "Cannot read the record from the file.");
                break;
            }

            response.record = employee;
            setResponseMessage(response,
                               exclusive ? "Record locked for modification."
                                         : "Record locked for reading.");
            break;
        }

        case REQ_COMMIT: {
            if (mode != LockMode::Exclusive || recordIndex < 0) {
                response.status = RESP_ERROR;
                setResponseMessage(
                    response,
                    "Commit is allowed only while holding an exclusive lock.");
                break;
            }

            Employee updated = request.record;
            updated.num = request.key;  // the key itself is never changed
            updated.name[EMPLOYEE_NAME_CAPACITY - 1] = '\0';
            if (!database.writeRecord(recordIndex, updated)) {
                response.status = RESP_ERROR;
                setResponseMessage(response,
                                   "Cannot write the record to the file.");
                break;
            }

            response.record = updated;
            setResponseMessage(response, "The record was updated.");
            break;
        }

        case REQ_RELEASE: {
            if (mode == LockMode::None) {
                response.status = RESP_ERROR;
                setResponseMessage(response,
                                   "No record access is currently held.");
                break;
            }
            releaseLock();
            setResponseMessage(response, "Access to the record finished.");
            break;
        }

        case REQ_EXIT: {
            releaseLock();
            setResponseMessage(response, "Client session finished.");
            running = false;
            break;
        }

        default: {
            response.status = RESP_ERROR;
            setResponseMessage(response, "Unknown request type.");
            break;
        }
        }

        if (!sendResponse(connection, response)) {
            break;
        }
    }

    releaseLock();
    logLine("[server] Client #" + std::to_string(clientNumber) + " finished.");
}

void handlePipeClient(int clientNumber, HANDLE pipe, Database& database) {
    const BOOL connected = ConnectNamedPipe(pipe, nullptr);
    const DWORD connectError = GetLastError();
    if (!connected && connectError != ERROR_PIPE_CONNECTED) {
        logLine("[server] Client #" + std::to_string(clientNumber) +
                ": connection failed, error " +
                std::to_string(connectError) + ".");
        CloseHandle(pipe);
        return;
    }

    Connection connection(pipe);
    serveClient(clientNumber, connection, database);
    connection.close();
}

std::string executableDirectory() {
    std::vector<char> buffer(MAX_PATH);
    for (;;) {
        const DWORD length =
            GetModuleFileNameA(nullptr, buffer.data(),
                               static_cast<DWORD>(buffer.size()));
        if (length == 0) {
            return std::string();
        }
        if (length < buffer.size()) {
            break;
        }
        buffer.resize(buffer.size() * 2);
    }
    std::string path(buffer.data());
    const std::size_t separator = path.find_last_of("\\/");
    return separator == std::string::npos ? std::string()
                                           : path.substr(0, separator);
}

bool launchClients(int clientCount, std::vector<PROCESS_INFORMATION>& processes) {
    const std::string directory = executableDirectory();
    if (directory.empty()) {
        std::cout << "Cannot determine the server executable directory."
                  << std::endl;
        return false;
    }

    const std::string clientPath = directory + "\\Client.exe";
    if (GetFileAttributesA(clientPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::cout << "Cannot find '" << clientPath << "'." << std::endl;
        return false;
    }

    for (int i = 0; i < clientCount; ++i) {
        std::string commandLine = "\"" + clientPath + "\"";
        std::vector<char> mutableCommand(commandLine.begin(),
                                         commandLine.end());
        mutableCommand.push_back('\0');

        STARTUPINFOA startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};

        if (!CreateProcessA(clientPath.c_str(), mutableCommand.data(), nullptr,
                            nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr,
                            nullptr, &startup, &process)) {
            std::cout << "Cannot start Client process #" << (i + 1)
                      << ", error " << GetLastError() << "." << std::endl;
            for (const PROCESS_INFORMATION& started : processes) {
                CloseHandle(started.hThread);
                CloseHandle(started.hProcess);
            }
            processes.clear();
            return false;
        }

        processes.push_back(process);
        std::cout << "[server] Started Client process #" << (i + 1)
                  << " (PID " << process.dwProcessId << ")." << std::endl;
    }
    return true;
}

bool runPipeServer(int clientCount, Database& database) {
    std::vector<HANDLE> pipes;
    pipes.reserve(static_cast<std::size_t>(clientCount));

    for (int i = 0; i < clientCount; ++i) {
        HANDLE pipe = CreateNamedPipeA(
            PIPE_NAME, PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
            PIPE_UNLIMITED_INSTANCES, PIPE_BUFFER_SIZE, PIPE_BUFFER_SIZE, 0,
            nullptr);
        if (pipe == INVALID_HANDLE_VALUE) {
            std::cout << "Cannot create a named pipe instance, error "
                      << GetLastError() << "." << std::endl;
            for (HANDLE created : pipes) {
                CloseHandle(created);
            }
            return false;
        }
        pipes.push_back(pipe);
    }

    std::vector<PROCESS_INFORMATION> processes;
    processes.reserve(static_cast<std::size_t>(clientCount));
    if (!launchClients(clientCount, processes)) {
        for (HANDLE pipe : pipes) {
            CloseHandle(pipe);
        }
        return false;
    }

    std::vector<std::thread> threads;
    threads.reserve(static_cast<std::size_t>(clientCount));
    for (int i = 0; i < clientCount; ++i) {
        threads.emplace_back(handlePipeClient, i + 1, pipes[i],
                             std::ref(database));
    }

    for (std::thread& thread : threads) {
        thread.join();
    }

    for (const PROCESS_INFORMATION& process : processes) {
        WaitForSingleObject(process.hProcess, 5000);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }

    return true;
}

std::string localIpv4Addresses() {
    char hostName[256] = {0};
    if (gethostname(hostName, sizeof(hostName)) != 0) {
        return std::string();
    }

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* addresses = nullptr;
    if (getaddrinfo(hostName, nullptr, &hints, &addresses) != 0) {
        return std::string();
    }

    std::string result;
    for (addrinfo* address = addresses; address != nullptr;
         address = address->ai_next) {
        const sockaddr_in* ipv4 =
            reinterpret_cast<const sockaddr_in*>(address->ai_addr);
        const std::string text = inet_ntoa(ipv4->sin_addr);
        if (!text.empty() && result.find(text) == std::string::npos) {
            if (!result.empty()) {
                result += ", ";
            }
            result += text;
        }
    }

    freeaddrinfo(addresses);
    return result;
}

bool runTcpServer(int port, Database& database) {
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) {
        std::cout << "Cannot create a TCP socket, error " << WSAGetLastError()
                  << "." << std::endl;
        return false;
    }

    BOOL reuse = TRUE;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<u_short>(port));

    if (bind(listener, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) == SOCKET_ERROR) {
        std::cout << "Cannot bind TCP port " << port << ", error "
                  << WSAGetLastError() << "." << std::endl;
        closesocket(listener);
        return false;
    }

    if (listen(listener, SOMAXCONN) == SOCKET_ERROR) {
        std::cout << "Cannot listen on TCP port " << port << ", error "
                  << WSAGetLastError() << "." << std::endl;
        closesocket(listener);
        return false;
    }

    std::cout << "[server] TCP server is listening on 0.0.0.0:" << port
              << ". Waiting for a client..." << std::endl;
    const std::string addresses = localIpv4Addresses();
    if (!addresses.empty()) {
        std::cout << "[server] Local IPv4 address(es): " << addresses
                  << std::endl;
    }

    sockaddr_in peer{};
    int peerLength = sizeof(peer);
    SOCKET clientSocket =
        accept(listener, reinterpret_cast<sockaddr*>(&peer), &peerLength);
    closesocket(listener);
    if (clientSocket == INVALID_SOCKET) {
        std::cout << "Cannot accept a TCP client, error " << WSAGetLastError()
                  << "." << std::endl;
        return false;
    }

    std::cout << "[server] TCP client connected from "
              << inet_ntoa(peer.sin_addr) << ":" << ntohs(peer.sin_port) << "."
              << std::endl;

    Connection connection(clientSocket);
    serveClient(1, connection, database);
    connection.close();
    return true;
}

} 

int main() {
    SetConsoleOutputCP(CP_UTF8);

    std::cout << "=== Laboratory work No. 5. Server (named pipes / TCP) ==="
              << std::endl;

    Database database;
    if (!database.createFromConsole()) {
        std::cout << "Server initialization failed." << std::endl;
        return 1;
    }
    database.print("Created binary file");

    int transport = 1;
    if (!readInt("Transport (1 - local named pipes, 2 - TCP network): ",
                 transport, 1, 2)) {
        return 1;
    }

    WinsockGuard winsock;
    bool served = false;

    if (transport == 1) {
        int clientCount = 0;
        if (!readInt("Number of Client processes: ", clientCount, 1, 255)) {
            return 1;
        }
        served = runPipeServer(clientCount, database);
    } else {
        if (!winsock.ok()) {
            std::cout << "Cannot initialize Winsock." << std::endl;
            return 1;
        }
        int port = DEFAULT_TCP_PORT;
        if (!readInt("TCP port: ", port, 1, 65535)) {
            return 1;
        }
        std::cout << "Start Client.exe on another device/VM and connect to "
                     "this machine's IP address and port "
                  << port << "." << std::endl;
        served = runTcpServer(port, database);
    }

    if (!served) {
        std::cout << "Server failed to serve the client." << std::endl;
        return 1;
    }

    database.print("Modified binary file");
    if (transport == 1) {
        std::cout << "\nAll Client processes have finished." << std::endl;
    } else {
        std::cout << "\nThe TCP client has finished." << std::endl;
    }

    for (;;) {
        std::string command;
        if (!readLine("Enter command ('exit' to terminate the server): ",
                      command)) {
            break;
        }
        std::transform(command.begin(), command.end(), command.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        if (command == "exit" || command == "0") {
            break;
        }
        std::cout << "Unknown command. Use 'exit' to terminate the server."
                  << std::endl;
    }

    std::cout << "Server stopped." << std::endl;
    return 0;
}
