#include <windows.h>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "header.h"

// cd D:\labs\Os\lab4
// $env:Birilo = "D:\labs\Os\lab4\messages.bin"
// .\reciever.exe

// PS D:\labs\Os\lab4> g++ -static reciever.cpp -o reciever.exe
// >> g++ -static sender.cpp -o Sender.exe


using namespace std;

const char* ENV_VAR_NAME = "Birilo";

int main() {

    string fileName;
    int capacity;

    cout << "1 - enter file name from console\n"
         << "2 - get file name from environment variable\n> ";
    int choice;
    cin >> choice;

    if (choice == 1) {
        cout << "Enter binary file name: ";
        cin >> fileName;
    }
    else if (choice == 2) {
        char* buf = nullptr;
        size_t len = 0;
        if (_dupenv_s(&buf, &len, ENV_VAR_NAME) != 0 || buf == nullptr) {
            cout << "Environment variable '" << ENV_VAR_NAME << "' not found.\n";
            return 1;
        }
        fileName = buf;
        free(buf);  
        cout << "File name from environment: " << fileName << "\n";
    }
    else {
        cout << "Unknown choice.\n";
        return 1;
    }

    cout << "Enter number of records: ";
    cin >> capacity;
    if (capacity <= 0) {
        cout << "Number of records must be positive.\n";
        return 1;
    }

    {
        ofstream fout(fileName, ios::binary | ios::trunc);
        if (!fout) {
            cout << "Cannot create file.\n";
            return 1;
        }
        Header h = { capacity, 0, 0 };
        fout.write(reinterpret_cast<char*>(&h), sizeof(h));
        char emptyMsg[MSG_LEN] = { 0 };
        for (int i = 0; i < capacity; ++i)
            fout.write(emptyMsg, MSG_LEN);
    }

    int senderCount;
    cout << "Enter number of Sender processes: ";
    cin >> senderCount;
    if (senderCount <= 0) {
        cout << "Number of Sender processes must be positive.\n";
        return 1;
    }

    HANDLE hMutex = CreateMutexA(NULL, FALSE, MUTEX_NAME);
    HANDLE hEmpty = CreateSemaphoreA(NULL, capacity, capacity, EMPTY_SEM_NAME);
    HANDLE hFull = CreateSemaphoreA(NULL, 0, capacity, FULL_SEM_NAME);
    HANDLE hReady = CreateSemaphoreA(NULL, 0, senderCount, READY_SEM_NAME);
    if (!hMutex || !hEmpty || !hFull || !hReady) {
        cout << "Cannot create synchronization objects.\n";
        return 1;
    }

    vector<HANDLE> processes;
    for (int i = 0; i < senderCount; ++i) {
        string cmd = "Sender.exe " + fileName;
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        ZeroMemory(&pi, sizeof(pi));
        if (!CreateProcessA(NULL, &cmd[0], NULL, NULL, FALSE,
                            CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
            cout << "Cannot start Sender #" << i + 1 << "\n";
            return 1;
        }
        CloseHandle(pi.hThread);
        processes.push_back(pi.hProcess);
    }

    WaitForSingleObject(hReady, INFINITE);
    cout << "All Sender processes are ready.\n";

    while (true) {
        cout << "\n1 - read message\n0 - exit\n> ";
        int cmd;
        if (!(cin >> cmd) || cmd == 0)
            break;
        if (cmd != 1) {
            cout << "Unknown command.\n";
            continue;
        }

        WaitForSingleObject(hFull, INFINITE);
        WaitForSingleObject(hMutex, INFINITE);

        fstream f(fileName, ios::binary | ios::in | ios::out);
        Header h;
        f.read(reinterpret_cast<char*>(&h), sizeof(h));

        char msg[MSG_LEN + 1] = { 0 };
        f.seekg(sizeof(Header) + static_cast<streamoff>(h.head) * MSG_LEN);
        f.read(msg, MSG_LEN);

        h.head = (h.head + 1) % h.capacity;
        f.seekp(0);
        f.write(reinterpret_cast<char*>(&h), sizeof(h));
        f.close();

        ReleaseMutex(hMutex);
        ReleaseSemaphore(hEmpty, 1, NULL);  

        cout << "Received: " << msg << "\n";
    }

    for (HANDLE p : processes)
        CloseHandle(p);
    CloseHandle(hMutex);
    CloseHandle(hEmpty);
    CloseHandle(hFull);
    CloseHandle(hReady); 
    return 0;
}