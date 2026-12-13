#pragma once

#include <mutex>
#include <semaphore>

class RecordRwLock {
public:
    void lockShared() {
        std::lock_guard<std::mutex> guard(readMutex_);
        if (++readers_ == 1) {
            access_.acquire();
        }
    }

    void unlockShared() {
        std::lock_guard<std::mutex> guard(readMutex_);
        if (--readers_ == 0) {
            access_.release();
        }
    }

    void lockExclusive() {
        access_.acquire();
    }

    void unlockExclusive() {
        access_.release();
    }

private:
    std::mutex readMutex_;
    std::binary_semaphore access_{1};
    int readers_ = 0;
};
