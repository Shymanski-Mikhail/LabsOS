#include <windows.h>
#include <iostream>
#include <vector>
#include "MarkerData.h"

using namespace std;

DWORD WINAPI markerThread(LPVOID lpParam) {
    MarkerData* data = (MarkerData*)lpParam;

    WaitForSingleObject(data->startEvent, INFINITE);

    srand(data->index);

    while (true) {
        EnterCriticalSection(data->cs);
        int randomValue = rand();
        int idx = randomValue % data->arraySize;

        if (data->array[idx] == 0) {
            LeaveCriticalSection(data->cs);
            Sleep(5);
            EnterCriticalSection(data->cs);
            data->array[idx] = data->index;
            data->markedIndices.push_back(idx);
            LeaveCriticalSection(data->cs);
            Sleep(5);
            continue;
        }

        int markedCount = (int)data->markedIndices.size();
        cout << "Поток " << data->index << ": помечено " << markedCount << " элементов, невозможно пометить индекс " << idx << endl;
        LeaveCriticalSection(data->cs);

        SetEvent(data->cannotContinueEvent);

        WaitForSingleObject(data->continueEvent, INFINITE);

        if (data->terminateFlag) {
            EnterCriticalSection(data->cs);
            for (int markedIdx : data->markedIndices) {
                data->array[markedIdx] = 0;
            }
            LeaveCriticalSection(data->cs);
            return 0;
        }
    }
}