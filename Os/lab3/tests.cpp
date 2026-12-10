#include <gtest/gtest.h>
#include <windows.h>
#include <iostream>
#include <sstream>
#include <vector>

#include "marker.h"

using namespace std;
// rm -rf build
// cmake -S . -B build -G "MinGW Makefiles"
// cmake --build build
// ./build/lab_tests.exe

class MarkerTest : public ::testing::Test {
protected:
    ostringstream captured;          
    streambuf* oldCout = nullptr;

    void SetUp() override {
        oldCout = cout.rdbuf(captured.rdbuf());
        InitializeCriticalSection(&cs);
        hStartEvent.reset(CreateEvent(NULL, TRUE, FALSE, NULL));
        arr.clear();
        markers.clear();
    }

    void TearDown() override {
        if (!markers.empty()) {
            SetEvent(hStartEvent.get());         
            waitAllBlocked();
            for (size_t i = 0; i < markers.size(); ++i)
                if (!markers[i].finished)
                    terminateMarker(markers[i].id);
        }
        markers.clear();           
        hStartEvent.reset();
        DeleteCriticalSection(&cs);
        cout.rdbuf(oldCout);
    }

    void init(int n, int k) {
        arr.assign(n, 0);
        markers.clear();
        markers.resize(k);
        for (int i = 0; i < k; ++i) {
            markers[i].id = i + 1;
            markers[i].hBlocked.reset(CreateEvent(NULL, TRUE,  FALSE, NULL));
            markers[i].hContinue.reset(CreateEvent(NULL, FALSE, FALSE, NULL));
            markers[i].hTerminate.reset(CreateEvent(NULL, FALSE, FALSE, NULL));
        }
        for (int i = 0; i < k; ++i) {
            DWORD idThread;
            markers[i].hThread.reset(CreateThread(
                NULL, 0, marker,
                reinterpret_cast<LPVOID>(static_cast<INT_PTR>(markers[i].id)),
                0, &idThread));
        }
    }

    void startMarkers() {
        SetEvent(hStartEvent.get());
    }

    bool waitAllBlocked() {
        vector<HANDLE> h;
        for (size_t i = 0; i < markers.size(); ++i)
            if (!markers[i].finished)
                h.push_back(markers[i].hBlocked.get());
        if (h.empty())
            return true;
        return WaitForMultipleObjects(static_cast<DWORD>(h.size()), h.data(), TRUE, 5000)
               == WAIT_OBJECT_0;
    }

    void terminateMarker(int id) {
        MarkerParams& m = markers[id - 1];
        SetEvent(m.hTerminate.get());
        WaitForSingleObject(m.hThread.get(), 5000);
        m.hThread.reset();
        m.hBlocked.reset();
        m.hContinue.reset();
        m.hTerminate.reset();
        m.finished = true;
    }

    void continueAll() {
        for (size_t i = 0; i < markers.size(); ++i) {
            if (!markers[i].finished) {
                ResetEvent(markers[i].hBlocked.get());
                SetEvent(markers[i].hContinue.get());
            }
        }
    }

    vector<int> snapshot() {
        EnterCriticalSection(&cs);
        vector<int> copy = arr;
        LeaveCriticalSection(&cs);
        return copy;
    }
};

TEST_F(MarkerTest, PrintArrayPrintsAllElements) {
    arr = {1, 0, 2};

    printArray();

    EXPECT_EQ(captured.str(), "Массив: 1 0 2 \n");
}

TEST_F(MarkerTest, MarkersDoNothingBeforeStartSignal) {
    init(10, 3);

    Sleep(100);

    EXPECT_EQ(snapshot(), vector<int>(10, 0));
    for (size_t i = 0; i < markers.size(); ++i)
        EXPECT_EQ(WaitForSingleObject(markers[i].hBlocked.get(), 0), static_cast<DWORD>(WAIT_TIMEOUT));
}


TEST_F(MarkerTest, SingleMarkerMarksCellAndThenBlocks) {
    init(1, 1);
    startMarkers();

    ASSERT_TRUE(waitAllBlocked());

    EXPECT_EQ(snapshot(), vector<int>(1, 1));
    EXPECT_NE(captured.str().find("Marker #1"), string::npos);
}

TEST_F(MarkerTest, ArrayContainsOnlyValidMarkerIds) {
    const int k = 4;
    init(30, k);
    startMarkers();

    ASSERT_TRUE(waitAllBlocked());

    int nonZero = 0;
    vector<int> a = snapshot();
    for (size_t i = 0; i < a.size(); ++i) {
        EXPECT_GE(a[i], 0);
        EXPECT_LE(a[i], k);
        if (a[i] != 0) ++nonZero;
    }
    EXPECT_GT(nonZero, 0);
}

TEST_F(MarkerTest, TerminatedMarkerClearsOnlyItsOwnCells) {
    init(40, 3);
    startMarkers();
    ASSERT_TRUE(waitAllBlocked());

    vector<int> before = snapshot();

    terminateMarker(2);

    vector<int> after = snapshot();
    ASSERT_EQ(before.size(), after.size());
    for (size_t i = 0; i < before.size(); ++i) {
        if (before[i] == 2)
            EXPECT_EQ(after[i], 0) << "ячейка " << i << " должна быть обнулена";
        else
            EXPECT_EQ(after[i], before[i]) << "ячейка " << i << " не должна меняться";
    }
    EXPECT_TRUE(markers[1].finished);
    EXPECT_FALSE(markers[0].finished);
    EXPECT_FALSE(markers[2].finished);
}

TEST_F(MarkerTest, MarkerResumesAfterContinueSignal) {
    init(1, 1);
    startMarkers();
    ASSERT_TRUE(waitAllBlocked());

    continueAll();                      

    ASSERT_TRUE(waitAllBlocked());       
    EXPECT_EQ(snapshot(), vector<int>(1, 1));

    string out = captured.str();
    size_t first = out.find("Marker #1");
    ASSERT_NE(first, string::npos);
    EXPECT_NE(out.find("Marker #1", first + 1), string::npos);
}

TEST_F(MarkerTest, TerminatingAllMarkersOneByOneLeavesArrayEmpty) {
    const int n = 20, k = 3;
    init(n, k);
    startMarkers();

    for (int id = 1; id <= k; ++id) {
        ASSERT_TRUE(waitAllBlocked());
        terminateMarker(id);
        EXPECT_TRUE(markers[id - 1].finished);

        vector<int> a = snapshot();
        for (size_t i = 0; i < a.size(); ++i)
            EXPECT_NE(a[i], id);

        continueAll();
    }

    EXPECT_EQ(snapshot(), vector<int>(n, 0));
}