// Лабораторная работа №4. Синхронизация процессов.
// Процесс Sender (Windows, WinAPI).
#include "header.h"
#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>



int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: Sender.exe <binary file name>\n";
        return 1;
    }
    string fileName = argv[1];

    HANDLE hMutex = OpenMutexA(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, MUTEX_NAME);
    HANDLE hEmpty = OpenSemaphoreA(SYNCHRONIZE | SEMAPHORE_MODIFY_STATE, FALSE, EMPTY_SEM_NAME);
    HANDLE hFull = OpenSemaphoreA(SYNCHRONIZE | SEMAPHORE_MODIFY_STATE, FALSE, FULL_SEM_NAME);
    HANDLE hReady = OpenSemaphoreA(SYNCHRONIZE | SEMAPHORE_MODIFY_STATE, FALSE, READY_SEM_NAME);
    if (!hMutex || !hEmpty || !hFull || !hReady) {
        cout << "Cannot open synchronization objects.\n";
        system("pause");
        return 1;
    }

    {
        ifstream test(fileName, ios::binary);
        if (!test) {
            cout << "Cannot open file " << fileName << "\n";
            system("pause");
            return 1;
        }
    }

    ReleaseSemaphore(hReady, 1, NULL);

    while (true) {
        cout << "\n1 - send message\n0 - exit\n> ";
        int cmd;
        if (!(cin >> cmd) || cmd == 0)
            break;
        if (cmd != 1) {
            cout << "Unknown command.\n";
            continue;
        }

        string text;
        cout << "Enter message (less than " << MSG_LEN << " characters): ";
        cin >> text;
        if (text.size() >= static_cast<size_t>(MSG_LEN)) {
            cout << "Message is too long.\n";
            continue;
        }

        WaitForSingleObject(hEmpty, INFINITE);
        WaitForSingleObject(hMutex, INFINITE);

        fstream f(fileName, ios::binary | ios::in | ios::out);
        Header h;
        f.read(reinterpret_cast<char*>(&h), sizeof(h));

        char msg[MSG_LEN] = { 0 };
        strncpy_s(msg, text.c_str(), MSG_LEN - 1);
        f.seekp(sizeof(Header) + static_cast<streamoff>(h.tail) * MSG_LEN);
        f.write(msg, MSG_LEN);

        h.tail = (h.tail + 1) % h.capacity;
        f.seekp(0);
        f.write(reinterpret_cast<char*>(&h), sizeof(h));
        f.close();

        ReleaseMutex(hMutex);
        ReleaseSemaphore(hFull, 1, NULL);  
        cout << "Message sent.\n";
    }

    CloseHandle(hMutex);
    CloseHandle(hEmpty);
    CloseHandle(hFull);
    CloseHandle(hReady);
    return 0;
}