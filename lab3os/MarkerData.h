#pragma once

#include <vector>

struct MarkerData {
    int index;
    int* array;
    int arraySize;
    HANDLE startEvent;
    HANDLE cannotContinueEvent;
    HANDLE continueEvent;
    bool terminateFlag;
    std::vector<int> markedIndices;
    CRITICAL_SECTION* cs;
};