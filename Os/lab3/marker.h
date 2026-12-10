#pragma once

#include <windows.h>
#include <memory>
#include <vector>

struct HandleCloser
{
    void operator()(HANDLE h) const {
        if (h) {
            CloseHandle(h);
        }
    }
};
using UniqueHandle = std::unique_ptr<void, HandleCloser>;

struct MarkerParams {
    int          id = 0;        
    UniqueHandle hThread;      
    UniqueHandle hBlocked;     
    UniqueHandle hContinue;     
    UniqueHandle hTerminate;    
    bool         finished = false;  
};

extern std::vector<int>          arr;         
extern std::vector<MarkerParams> markers;     
extern CRITICAL_SECTION          cs;         
extern UniqueHandle              hStartEvent;

void printArray();

DWORD WINAPI marker(LPVOID param);