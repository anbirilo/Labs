#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iostream>
#include <string>

struct employee {
    int id;
    char name[10];
    double hours;
};

enum class Command : int {
    Read = 1,
    Modify = 2,
    Save = 3,
    Release = 4,
    Exit = 5
};

enum class Status : int {
    Ok = 0,
    NotFound = 1,
    Error = 2
};

struct Request {
    Command command;
    int id;
    employee data;
};

struct Response {
    Status status;
    employee data;
};

const char PIPE_NAME[] = "\\\\.\\pipe\\5pipe";
const int TCP_PORT = 1024;

bool writeExact(HANDLE pipe, const void* buffer, DWORD size) {
    const char* ptr = static_cast<const char*>(buffer);

    while (size > 0) {
        DWORD written = 0;

        if (!WriteFile(pipe, ptr, size, &written, NULL) || written == 0) {
            return false;
        }

        ptr += written;
        size -= written;
    }

    return true;
}

bool readExact(HANDLE pipe, void* buffer, DWORD size) {
    char* ptr = static_cast<char*>(buffer);

    while (size > 0) {
        DWORD received = 0;

        if (!ReadFile(pipe, ptr, size, &received, NULL) || received == 0) {
            return false;
        }

        ptr += received;
        size -= received;
    }

    return true;
}

void printEmployee(const employee& emp) {
    std::cout << "ID: " << emp.id <<std::endl
              << " Name: " << emp.name <<std::endl
              << " Hours: " << emp.hours << '\n';
}

bool writeExact(SOCKET sock, const void* buffer, int size) {
    const char* ptr = static_cast<const char*>(buffer);

    while (size > 0) {
        int sent = send(sock, ptr, size, 0);

        if (sent <= 0) {
            return false;
        }

        ptr += sent;
        size -= sent;
    }

    return true;
}

bool readExact(SOCKET sock, void* buffer, int size) {
    char* ptr = static_cast<char*>(buffer);

    while (size > 0) {
        int received = recv(sock, ptr, size, 0);

        if (received <= 0) {
            return false;
        }

        ptr += received;
        size -= received;
    }

    return true;
}

template<typename T>
bool sendData(SOCKET sock, const T& data) {
    return writeExact(sock, &data, sizeof(T));
}

template<typename T>
bool receiveData(SOCKET sock, T& data) {
    return readExact(sock, &data, sizeof(T));
}

template<typename T>
bool sendData(HANDLE pipe, const T& data) {
    return writeExact(pipe, &data, sizeof(T));
}

template<typename T>
bool receiveData(HANDLE pipe, T& data) {
    return readExact(pipe, &data, sizeof(T));
}