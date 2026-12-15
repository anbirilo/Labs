#pragma once

#include <windows.h>
#include <stdexcept>

class RecordLock {
private:
    int readCount = 0;
    HANDLE readSemaphore;
    HANDLE accessSemaphore;

public:
    RecordLock() {
        readSemaphore = CreateSemaphore(NULL, 1, 1, NULL);

        if (readSemaphore == NULL) {
            throw std::runtime_error("Cannot create readSem");
        }

        accessSemaphore = CreateSemaphore(NULL, 1, 1, NULL);

        if (accessSemaphore == NULL) {
            CloseHandle(readSemaphore);
            throw std::runtime_error("Cannot create access");
        }
    }

    ~RecordLock() {
        CloseHandle(readSemaphore);
        CloseHandle(accessSemaphore);
    }

    RecordLock(const RecordLock&) = delete;
    RecordLock& operator=(const RecordLock&) = delete;

    void lockRead() {
        WaitForSingleObject(readSemaphore, INFINITE);

        readCount++;

        if (readCount == 1) {
            WaitForSingleObject(accessSemaphore, INFINITE);
        }

        ReleaseSemaphore(readSemaphore, 1, NULL);
    }

    void unlockRead() {
        WaitForSingleObject(readSemaphore, INFINITE);

        readCount--;

        if (readCount == 0) {
            ReleaseSemaphore(accessSemaphore, 1, NULL);
        }

        ReleaseSemaphore(readSemaphore, 1, NULL);
    }

    void lockWrite() {
        WaitForSingleObject(accessSemaphore, INFINITE);
    }

    void unlockWrite() {
        ReleaseSemaphore(accessSemaphore, 1, NULL);
    }
};