#pragma once

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#define NOMINMAX
#include <windows.h>
#include <iostream>
#include <string>

struct employee {
    int num;        
    char name[10];  
    double hours;   
};

enum class MessageType : int {
    REQ_READ = 1,          
    REQ_MODIFY = 2,       
    REQ_WRITE = 3,         
    REQ_FINISH_READ = 4,   
    REQ_FINISH_MODIFY = 5, 
    REQ_EXIT = 6,         

    RESP_OK = 10,        
    RESP_NOT_FOUND = 11,   
    RESP_ERROR = 12        
};

struct PipeMessage {
    MessageType type;
    int num;
    employee record;
    char text[64];
};

inline void SafeCopyString(char* dest, size_t destSize, const std::string& src) {
    std::memset(dest, 0, destSize);
    if (destSize == 0) return;
    size_t copyLen = (src.length() < destSize - 1) ? src.length() : (destSize - 1);
    for (size_t i = 0; i < copyLen; ++i) {
        dest[i] = src[i];
    }
    dest[copyLen] = '\0';
}

inline bool SendPipeMessage(HANDLE hPipe, const PipeMessage& msg) {
    DWORD bytesWritten = 0;
    BOOL success = WriteFile(
        hPipe,
        &msg,
        sizeof(PipeMessage),
        &bytesWritten,
        NULL
    );
    return success && (bytesWritten == sizeof(PipeMessage));
}

inline bool ReadPipeMessage(HANDLE hPipe, PipeMessage& msg) {
    DWORD bytesRead = 0;
    BOOL success = ReadFile(
        hPipe,
        &msg,
        sizeof(PipeMessage),
        &bytesRead,
        NULL
    );
    return success && (bytesRead == sizeof(PipeMessage));
}
