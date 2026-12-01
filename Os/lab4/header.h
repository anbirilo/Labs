#pragma once 
using namespace std;

const int MSG_LEN = 20;

struct Header {
    int capacity;
    int head;
    int tail;
};

const char* MUTEX_NAME = "Lab4_FileMutex";
const char* EMPTY_SEM_NAME = "Lab4_EmptySem";
const char* FULL_SEM_NAME = "Lab4_FullSem";
const char* READY_SEM_NAME = "Lab4_ReadySem";