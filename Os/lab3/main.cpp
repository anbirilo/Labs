#include <windows.h>
#include <iostream>
#include <vector>

#include "marker.h"

using namespace std;

int main() {
    SetConsoleOutputCP(CP_UTF8); 

    int n;
    cout << "Размерность массива: ";
    cin >> n;
    if (n <= 0) {
        cout << "Размерность должна быть положительной." << endl;
        return 1;
    }
    arr.assign(n, 0);


    int k;
    cout << "Количество потоков marker: ";
    cin >> k;
    if (k < 1 || k > MAXIMUM_WAIT_OBJECTS) {
        cout << "Количество потоков должно быть от 1 до " << MAXIMUM_WAIT_OBJECTS << "." << endl;
        return 1;
    }

    InitializeCriticalSection(&cs);
    hStartEvent.reset(CreateEvent(NULL, TRUE, FALSE, NULL));  
    if (!hStartEvent)
        return GetLastError();

    markers.resize(k);  
    for (int i = 0; i < k; ++i) {
        markers[i].id = i + 1;
        markers[i].hBlocked.reset(CreateEvent(NULL, TRUE,  FALSE, NULL));
        markers[i].hContinue.reset(CreateEvent(NULL, FALSE, FALSE, NULL));
        markers[i].hTerminate.reset(CreateEvent(NULL, FALSE, FALSE, NULL));
        if (!markers[i].hBlocked || !markers[i].hContinue || !markers[i].hTerminate)
            return GetLastError();
    }
    for (int i = 0; i < k; ++i) {
        DWORD idThread;
        markers[i].hThread.reset(CreateThread(
            NULL, 0, marker,
            reinterpret_cast<LPVOID>(static_cast<INT_PTR>(markers[i].id)),
            0, &idThread));
        if (!markers[i].hThread)
            return GetLastError();
    }

    SetEvent(hStartEvent.get());

    int active = k;
    while (active > 0) {
        vector<HANDLE> blocked;
        for (int i = 0; i < k; ++i)
            if (!markers[i].finished)
                blocked.push_back(markers[i].hBlocked.get());
        WaitForMultipleObjects(static_cast<DWORD>(blocked.size()), blocked.data(), TRUE, INFINITE);

        printArray();

        int num;
        while (true) {
            cout << "Номер потока marker для завершения: ";
            cin >> num;
            if (num >= 1 && num <= k && !markers[num - 1].finished)
                break;
            cout << "Нет такого активного потока, повторите ввод." << endl;
        }
        MarkerParams& target = markers[num - 1];

        SetEvent(target.hTerminate.get());

        WaitForSingleObject(target.hThread.get(), INFINITE);
        target.hThread.reset();
        target.hBlocked.reset();
        target.hContinue.reset();
        target.hTerminate.reset();
        target.finished = true;
        --active;

        printArray();

        for (int i = 0; i < k; ++i) {
            if (!markers[i].finished) {
                ResetEvent(markers[i].hBlocked.get());
                SetEvent(markers[i].hContinue.get());
            }
        }
    }

    cout << "Все потоки marker завершили работу." << endl;

    DeleteCriticalSection(&cs); 
    return 0;
}