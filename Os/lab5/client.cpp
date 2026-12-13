
#include "common.h"

#include <cmath>
#include <cctype>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

namespace {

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
    std::cout << prompt;
    std::cout.flush();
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
        }
        std::cout << "Invalid value. Expected an integer in the range ["
                  << minimum << "; " << maximum << "]." << std::endl;
    }
}

bool readDouble(const std::string& prompt, double& value) {
    for (;;) {
        std::string text;
        if (!readLine(prompt, text)) {
            return false;
        }
        try {
            std::size_t processed = 0;
            double parsed = std::stod(text, &processed);
            if (processed == text.size() && std::isfinite(parsed) &&
                parsed >= 0.0 && parsed <= 1000000.0) {
                value = parsed;
                return true;
            }
        } catch (const std::exception&) {
        }
        std::cout << "Invalid value. Expected a non-negative number."
                  << std::endl;
    }
}

bool readEmployeeName(std::string& name) {
    for (;;) {
        if (!readLine("New name (max " + std::to_string(EMPLOYEE_NAME_MAX) +
                          " chars): ",
                      name)) {
            return false;
        }
        if (!name.empty() &&
            name.size() <= static_cast<std::size_t>(EMPLOYEE_NAME_MAX)) {
            return true;
        }
        std::cout << "The name must contain from 1 to " << EMPLOYEE_NAME_MAX
                  << " characters." << std::endl;
    }
}

void printEmployee(const Employee& employee) {
    std::cout << "  ID    : " << employee.num << std::endl;
    std::cout << "  Name  : " << employeeName(employee) << std::endl;
    std::cout << "  Hours : " << std::fixed << std::setprecision(2)
              << employee.hours << std::endl;
}

HANDLE connectToPipe() {
    std::cout << "Connecting to the local server through the named pipe..."
              << std::endl;

    // Lecture 8: connect to the server's named pipe. If all pipe instances
    // are busy, WaitNamedPipe waits until one of them becomes available.
    for (int attempt = 0; attempt < 100; ++attempt) {
        HANDLE pipe =
            CreateFileA(PIPE_NAME, GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                        OPEN_EXISTING, 0, nullptr);
        if (pipe != INVALID_HANDLE_VALUE) {
            return pipe;
        }

        const DWORD error = GetLastError();
        if (error == ERROR_PIPE_BUSY) {
            WaitNamedPipeA(PIPE_NAME, 200);
        } else {
            Sleep(100);
        }
    }

    std::cout << "Cannot connect to the local server. Start Server.exe first."
              << std::endl;
    return INVALID_HANDLE_VALUE;
}

Connection connectToTcp(const std::string& host, int port) {
    std::cout << "Connecting to " << host << ":" << port << " via TCP..."
              << std::endl;

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* addresses = nullptr;
    const std::string portText = std::to_string(port);
    if (getaddrinfo(host.c_str(), portText.c_str(), &hints, &addresses) != 0) {
        std::cout << "Cannot resolve the server address '" << host << "'."
                  << std::endl;
        return Connection();
    }

    for (addrinfo* address = addresses; address != nullptr;
         address = address->ai_next) {
        SOCKET socketHandle =
            socket(address->ai_family, address->ai_socktype,
                   address->ai_protocol);
        if (socketHandle == INVALID_SOCKET) {
            continue;
        }

        if (connect(socketHandle, address->ai_addr,
                    static_cast<int>(address->ai_addrlen)) == 0) {
            freeaddrinfo(addresses);
            return Connection(socketHandle);
        }

        closesocket(socketHandle);
    }

    freeaddrinfo(addresses);
    std::cout << "Cannot connect to the server " << host << ":" << port
              << ". Check the address, port and firewall." << std::endl;
    return Connection();
}

bool readServerAddress(std::string& host) {
    if (!readLine("Server address (IP or name, default 127.0.0.1): ", host)) {
        return false;
    }
    if (host.empty()) {
        host = "127.0.0.1";
    }
    return true;
}

bool readTcpPort(int& port) {
    for (;;) {
        std::string text;
        if (!readLine("TCP port (default " + std::to_string(DEFAULT_TCP_PORT) +
                          "): ",
                      text)) {
            return false;
        }
        if (text.empty()) {
            port = DEFAULT_TCP_PORT;
            return true;
        }
        try {
            std::size_t processed = 0;
            long long parsed = std::stoll(text, &processed);
            if (processed == text.size() && parsed >= 1 && parsed <= 65535) {
                port = static_cast<int>(parsed);
                return true;
            }
        } catch (const std::exception&) {
        }
        std::cout << "Invalid port. Expected an integer in the range [1; "
                     "65535]."
                  << std::endl;
    }
}

bool exchange(Connection& connection, const Request& request,
              Response& response) {
    if (!sendRequest(connection, request)) {
        std::cout << "Connection to the server was lost while sending a "
                     "request."
                  << std::endl;
        return false;
    }

    std::cout << "Waiting for the server..." << std::endl;
    if (!receiveResponse(connection, response)) {
        std::cout << "Connection to the server was lost while receiving a "
                     "response."
                  << std::endl;
        return false;
    }

    if (response.status != RESP_OK) {
        std::cout << "Server error: " << response.message << std::endl;
    }
    return true;
}

bool finishAccess(Connection& connection) {
    for (;;) {
        int command = 0;
        if (!readInt("Finish access to the record? (1 - yes, 0 - no): ",
                     command, 0, 1)) {
            return false;
        }
        if (command != 1) {
            std::cout << "Access is still held. Finish it before the next "
                         "operation."
                      << std::endl;
            continue;
        }

        Request request{};
        request.type = REQ_RELEASE;

        Response response{};
        if (!exchange(connection, request, response)) {
            return false;
        }
        if (response.status == RESP_OK) {
            std::cout << "Access to the record finished." << std::endl;
            return true;
        }
    }
}

bool sendExit(Connection& connection) {
    Request request{};
    request.type = REQ_EXIT;

    Response response{};
    if (!exchange(connection, request, response)) {
        return false;
    }
    return true;
}

} 

int main() {
    SetConsoleOutputCP(CP_UTF8);

    std::cout << "=== Laboratory work No. 5. Client (named pipes / TCP) ==="
              << std::endl;

    WinsockGuard winsock;

    int transport = 1;
    if (!readInt("Connection type (1 - local named pipe, 2 - TCP network): ",
                 transport, 1, 2)) {
        return 1;
    }

    Connection connection;
    if (transport == 1) {
        connection = Connection(connectToPipe());
    } else {
        if (!winsock.ok()) {
            std::cout << "Cannot initialize Winsock." << std::endl;
            return 1;
        }

        std::string host;
        int port = DEFAULT_TCP_PORT;
        if (!readServerAddress(host) || !readTcpPort(port)) {
            return 1;
        }
        connection = connectToTcp(host, port);
    }

    if (!connection.valid()) {
        return 1;
    }

    std::cout << "Connected to the server." << std::endl;

    bool connectionAlive = true;
    while (connectionAlive) {
        std::cout << "\n=== Client menu ===" << std::endl;
        std::cout << "1 - modify a record" << std::endl;
        std::cout << "2 - read a record" << std::endl;
        std::cout << "0 - exit" << std::endl;

        int operation = 0;
        if (!readInt("Choose an operation: ", operation, 0, 2)) {
            break;
        }

        if (operation == 0) {
            break;
        }

        int key = 0;
        if (!readInt("Enter the employee ID (record key): ", key,
                     std::numeric_limits<int>::min(),
                     std::numeric_limits<int>::max())) {
            break;
        }

        Request request{};
        request.type = operation == 1 ? REQ_MODIFY : REQ_READ;
        request.key = key;

        Response response{};
        if (!exchange(connection, request, response)) {
            connectionAlive = false;
            break;
        }
        if (response.status != RESP_OK) {
            continue;
        }

        std::cout << "\nRecord received from the server:" << std::endl;
        printEmployee(response.record);

        if (operation == 1) {
            std::string name;
            double hours = response.record.hours;
            if (!readEmployeeName(name) ||
                !readDouble("New hours: ", hours)) {
                break;
            }

            Employee updated = response.record;
            updated.num = key;
            copyEmployeeName(updated, name);
            updated.hours = hours;

            int send = 0;
            if (!readInt("Send the modified record to the server? "
                         "(1 - yes, 0 - cancel): ",
                         send, 0, 1)) {
                break;
            }
            if (send == 1) {
                Request commit{};
                commit.type = REQ_COMMIT;
                commit.key = key;
                commit.record = updated;

                Response commitResponse{};
                if (!exchange(connection, commit, commitResponse)) {
                    connectionAlive = false;
                    break;
                }
                if (commitResponse.status == RESP_OK) {
                    std::cout << "The record was successfully updated."
                              << std::endl;
                }
            }
        }

        if (!finishAccess(connection)) {
            connectionAlive = false;
            break;
        }
    }

    if (connectionAlive) {
        sendExit(connection);
    }
    connection.close();
    std::cout << "Client finished." << std::endl;
    return 0;
}
