#pragma once

#include <condition_variable>
#include <mutex>


class RecordRwLock {
public:
    void lockShared() {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this] { return !writer_; });
        ++readers_;
    }

    void unlockShared() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            --readers_;
        }
        condition_.notify_all();
    }

    void lockExclusive() {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this] { return !writer_ && readers_ == 0; });
        writer_ = true;
    }

    void unlockExclusive() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            writer_ = false;
        }
        condition_.notify_all();
    }

private:
    std::mutex mutex_;
    std::condition_variable condition_;
    int readers_ = 0;
    bool writer_ = false;
};
