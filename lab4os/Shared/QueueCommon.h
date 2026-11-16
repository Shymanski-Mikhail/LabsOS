#pragma once

#define NOMINMAX
#include <windows.h>
#include <string>

constexpr int MAX_MESSAGE_LENGTH = 20;
constexpr int HEADER_SIZE = sizeof(int) * 2;

struct QueueHeader {
    int head;
    int tail;
};

inline std::string MakeMutexName(const std::string& filename) {
    return "Lab4_Mutex_" + filename;
}

inline std::string MakeFreeSlotsSemName(const std::string& filename) {
    return "Lab4_FreeSlots_" + filename;
}

inline std::string MakeMessagesSemName(const std::string& filename) {
    return "Lab4_Messages_" + filename;
}

inline std::string MakeReadySemName(const std::string& filename) {
    return "Lab4_Ready_" + filename;
}

inline std::string MakeShutdownEventName(const std::string& filename) {
    return "Lab4_Shutdown_" + filename;
}

inline std::string MakeSenderCountMutexName(const std::string& filename) {
    return "Lab4_SenderCount_" + filename;
}