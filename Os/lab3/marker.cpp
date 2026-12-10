#include "marker.h"

#include <iostream>
#include <cstdlib>

using namespace std;

vector<int>          arr;
vector<MarkerParams> markers;
CRITICAL_SECTION     cs;
UniqueHandle         hStartEvent;

void printArray() {
    EnterCriticalSection(&cs);
    cout << "Массив: ";
    for (size_t i = 0; i < arr.size(); ++i)
        cout << arr[i] << ' ';
    cout << endl;
    LeaveCriticalSection(&cs);
}

DWORD WINAPI marker(LPVOID param) {
    int id = static_cast<int>(reinterpret_cast<INT_PTR>(param));
    MarkerParams& self = markers[id - 1];

    WaitForSingleObject(hStartEvent.get(), INFINITE);

    srand(id);

    int marked = 0; 

    while (true) {
        int idx = rand() % static_cast<int>(arr.size());

        EnterCriticalSection(&cs);
        if (arr[idx] == 0) {                       
            Sleep(5);                              
            arr[idx] = id;                         
            ++marked;
            LeaveCriticalSection(&cs);
            Sleep(5);                              
            continue;                               
        }

        cout << "Marker #" << id
             << ": помечено элементов = " << marked
             << ", невозможно пометить индекс = " << idx << endl; 
        LeaveCriticalSection(&cs);

        SetEvent(self.hBlocked.get());             

        HANDLE commands[2] = { self.hTerminate.get(), self.hContinue.get() };
        DWORD r = WaitForMultipleObjects(2, commands, FALSE, INFINITE);

        if (r == WAIT_OBJECT_0) {                  
            for (size_t i = 0; i < arr.size(); ++i) 
                if (arr[i] == id)
                    arr[i] = 0;
            return 0;                            
        }
    }
}