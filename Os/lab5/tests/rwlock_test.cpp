// Unit tests for the readers-writer lock used by the server for each record.
// The lock semantics required by the assignment:
//   * readers do not block other readers;
//   * a writer waits for all readers;
//   * readers and other writers wait for an active writer;
//   * writers are mutually exclusive.

#include "../rwlock.h"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono;
using namespace std::chrono_literals;

int g_failures = 0;

void check(bool condition, const char* message) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << message << std::endl;
    if (!condition) {
        ++g_failures;
    }
}

void testReadersShareRecord() {
    RecordRwLock lock;
    std::atomic<bool> secondAcquired{false};

    lock.lockShared();
    std::thread reader([&] {
        lock.lockShared();
        secondAcquired = true;
        std::this_thread::sleep_for(100ms);
        lock.unlockShared();
    });

    std::this_thread::sleep_for(250ms);
    check(secondAcquired.load(),
          "a second reader is not blocked while a reader holds the record");
    lock.unlockShared();
    reader.join();
}

void testWriterWaitsForReader() {
    RecordRwLock lock;
    std::atomic<bool> writerAcquired{false};
    steady_clock::time_point acquiredAt;

    lock.lockShared();
    std::thread writer([&] {
        lock.lockExclusive();
        acquiredAt = steady_clock::now();
        writerAcquired = true;
        lock.unlockExclusive();
    });

    std::this_thread::sleep_for(250ms);
    check(!writerAcquired.load(), "a writer is blocked while a reader holds the record");

    const auto releasedAt = steady_clock::now();
    lock.unlockShared();
    while (!writerAcquired.load()) {
        std::this_thread::sleep_for(1ms);
    }
    const auto delay = duration_cast<milliseconds>(acquiredAt - releasedAt);
    check(delay.count() >= 0 && delay.count() < 500,
          "the writer continues immediately after the reader releases");
    writer.join();
}

void testReaderWaitsForWriter() {
    RecordRwLock lock;
    std::atomic<bool> readerAcquired{false};

    lock.lockExclusive();
    std::thread reader([&] {
        lock.lockShared();
        readerAcquired = true;
        lock.unlockShared();
    });

    std::this_thread::sleep_for(250ms);
    check(!readerAcquired.load(),
          "a reader is blocked while a writer holds the record");

    lock.unlockExclusive();
    while (!readerAcquired.load()) {
        std::this_thread::sleep_for(1ms);
    }
    check(true, "the reader continues after the writer releases the record");
    reader.join();
}

void testWritersAreMutuallyExclusive() {
    RecordRwLock lock;
    std::atomic<int> activeWriters{0};
    std::atomic<int> maximumWriters{0};
    std::atomic<int> finished{0};

    auto worker = [&] {
        lock.lockExclusive();
        const int active = ++activeWriters;
        int previous = maximumWriters.load();
        while (active > previous &&
               !maximumWriters.compare_exchange_weak(previous, active)) {
        }
        std::this_thread::sleep_for(80ms);
        --activeWriters;
        lock.unlockExclusive();
        ++finished;
    };

    std::vector<std::thread> writers;
    for (int i = 0; i < 4; ++i) {
        writers.emplace_back(worker);
    }
    for (std::thread& writer : writers) {
        writer.join();
    }

    check(finished.load() == 4, "all competing writers eventually finish");
    check(maximumWriters.load() == 1,
          "two writers never hold the same record simultaneously");
}

void testManyReadersAreSimultaneous() {
    RecordRwLock lock;
    std::atomic<int> activeReaders{0};
    std::atomic<int> maximumReaders{0};
    std::atomic<int> finished{0};

    auto worker = [&] {
        lock.lockShared();
        const int active = ++activeReaders;
        int previous = maximumReaders.load();
        while (active > previous &&
               !maximumReaders.compare_exchange_weak(previous, active)) {
        }
        std::this_thread::sleep_for(150ms);
        --activeReaders;
        lock.unlockShared();
        ++finished;
    };

    std::vector<std::thread> readers;
    for (int i = 0; i < 5; ++i) {
        readers.emplace_back(worker);
    }
    for (std::thread& reader : readers) {
        reader.join();
    }

    check(finished.load() == 5, "all readers finish");
    check(maximumReaders.load() >= 2,
          "multiple readers hold the record at the same time");
}

}  // namespace

int main() {
    testReadersShareRecord();
    testWriterWaitsForReader();
    testReaderWaitsForWriter();
    testWritersAreMutuallyExclusive();
    testManyReadersAreSimultaneous();

    if (g_failures != 0) {
        std::cout << g_failures << " test(s) failed." << std::endl;
        return 1;
    }
    std::cout << "All readers-writer lock tests passed." << std::endl;
    return 0;
}
