#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <cstring>
#include <limits>
#include <string>

struct Employee {
    int num;         
    char name[10];    
    double hours;   
};

static_assert(sizeof(Employee) == 24,
              "Employee must contain one int, char[10] and one double");

constexpr int EMPLOYEE_NAME_CAPACITY = sizeof(Employee::name);
constexpr int EMPLOYEE_NAME_MAX = EMPLOYEE_NAME_CAPACITY - 1;
constexpr int RESPONSE_MESSAGE_SIZE = 128;

enum RequestType : int {
    REQ_MODIFY = 1,   
    REQ_READ = 2,     
    REQ_COMMIT = 3,   
    REQ_RELEASE = 4,  
    REQ_EXIT = 5    
};

enum ResponseStatus : int {
    RESP_OK = 0,
    RESP_ERROR = 1
};

struct Request {
    int type;
    int key;            
    Employee record;    
};

struct Response {
    int status;
    Employee record;      
    char message[RESPONSE_MESSAGE_SIZE];
};

constexpr const char* PIPE_NAME = "\\\\.\\pipe\\lab5_employee_pipe";
constexpr DWORD PIPE_BUFFER_SIZE = 4096;

constexpr int DEFAULT_TCP_PORT = 5555;

class WinsockGuard {
public:
    WinsockGuard() {
        WSADATA data{};
        ready_ = WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }

    ~WinsockGuard() {
        if (ready_) {
            WSACleanup();
        }
    }

    WinsockGuard(const WinsockGuard&) = delete;
    WinsockGuard& operator=(const WinsockGuard&) = delete;

    bool ok() const { return ready_; }

private:
    bool ready_ = false;
};


class Connection {
public:
    enum class Kind {
        None,
        Pipe,
        Tcp
    };

    Connection() = default;

    explicit Connection(HANDLE pipe)
        : kind_(pipe == INVALID_HANDLE_VALUE ? Kind::None : Kind::Pipe),
          pipe_(pipe) {}

    explicit Connection(SOCKET socket)
        : kind_(socket == INVALID_SOCKET ? Kind::None : Kind::Tcp),
          socket_(socket) {}

    ~Connection() { close(); }

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    Connection(Connection&& other) noexcept { moveFrom(other); }

    Connection& operator=(Connection&& other) noexcept {
        if (this != &other) {
            close();
            moveFrom(other);
        }
        return *this;
    }

    bool valid() const {
        if (kind_ == Kind::Pipe) {
            return pipe_ != INVALID_HANDLE_VALUE;
        }
        if (kind_ == Kind::Tcp) {
            return socket_ != INVALID_SOCKET;
        }
        return false;
    }

    bool isTcp() const { return kind_ == Kind::Tcp; }

    void close() {
        if (kind_ == Kind::Pipe && pipe_ != INVALID_HANDLE_VALUE) {
            CloseHandle(pipe_);
            pipe_ = INVALID_HANDLE_VALUE;
        } else if (kind_ == Kind::Tcp && socket_ != INVALID_SOCKET) {
            closesocket(socket_);
            socket_ = INVALID_SOCKET;
        }
        kind_ = Kind::None;
    }

    bool readExact(void* data, DWORD size) {
        char* current = static_cast<char*>(data);
        DWORD remaining = size;

        if (kind_ == Kind::Pipe) {
            while (remaining > 0) {
                DWORD received = 0;
                if (!ReadFile(pipe_, current, remaining, &received, nullptr) ||
                    received == 0) {
                    return false;
                }
                current += received;
                remaining -= received;
            }
            return true;
        }

        if (kind_ == Kind::Tcp) {
            while (remaining > 0) {
                const int received =
                    recv(socket_, current,
                         static_cast<int>(remaining), 0);
                if (received <= 0) {
                    return false;
                }
                current += received;
                remaining -= static_cast<DWORD>(received);
            }
            return true;
        }

        return false;
    }

    bool writeExact(const void* data, DWORD size) {
        const char* current = static_cast<const char*>(data);
        DWORD remaining = size;

        if (kind_ == Kind::Pipe) {
            while (remaining > 0) {
                DWORD written = 0;
                if (!WriteFile(pipe_, current, remaining, &written, nullptr) ||
                    written == 0) {
                    return false;
                }
                current += written;
                remaining -= written;
            }
            return true;
        }

        if (kind_ == Kind::Tcp) {
            while (remaining > 0) {
                const int sent =
                    send(socket_, current, static_cast<int>(remaining), 0);
                if (sent <= 0) {
                    return false;
                }
                current += sent;
                remaining -= static_cast<DWORD>(sent);
            }
            return true;
        }

        return false;
    }

private:
    void moveFrom(Connection& other) {
        kind_ = other.kind_;
        pipe_ = other.pipe_;
        socket_ = other.socket_;

        other.kind_ = Kind::None;
        other.pipe_ = INVALID_HANDLE_VALUE;
        other.socket_ = INVALID_SOCKET;
    }

    Kind kind_ = Kind::None;
    HANDLE pipe_ = INVALID_HANDLE_VALUE;
    SOCKET socket_ = INVALID_SOCKET;
};

inline void copyEmployeeName(Employee& employee, const std::string& name) {
    std::memset(employee.name, 0, sizeof(employee.name));
    std::memcpy(employee.name, name.data(),
                name.size() < sizeof(employee.name) ? name.size()
                                                    : sizeof(employee.name));
}

inline std::string employeeName(const Employee& employee) {
    char buffer[EMPLOYEE_NAME_CAPACITY + 1] = {0};
    std::memcpy(buffer, employee.name, EMPLOYEE_NAME_CAPACITY);
    return std::string(buffer);
}

inline void setResponseMessage(Response& response, const std::string& text) {
    std::memset(response.message, 0, sizeof(response.message));
    const std::size_t length =
        text.size() < sizeof(response.message) ? text.size()
                                               : sizeof(response.message) - 1;
    std::memcpy(response.message, text.data(), length);
}

inline bool sendRequest(Connection& connection, const Request& request) {
    return connection.writeExact(&request, sizeof(request));
}

inline bool receiveRequest(Connection& connection, Request& request) {
    return connection.readExact(&request, sizeof(request));
}

inline bool sendResponse(Connection& connection, const Response& response) {
    return connection.writeExact(&response, sizeof(response));
}

inline bool receiveResponse(Connection& connection, Response& response) {
    return connection.readExact(&response, sizeof(response));
}
