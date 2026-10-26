#include <windows.h>
#include <iostream>
#include <string>
#include <vector>
#include "MarkerData.h"

using namespace std;

DWORD WINAPI markerThread(LPVOID lpParam);

int readInt(const char* message) {
    string line;
    while (true) {
        cout << message;
        if (!getline(cin, line)) {
            return 0;
        }

        if (line.empty()) {
            cout << "Пустой ввод" << endl;
            continue;
        }

        try {
            size_t pos;
            int value = stoi(line, &pos);

            if (pos != line.length()) {
                cout << "Лишние символы" << endl;
                continue;
            }

            return value;
        }
        catch (...) {
            cout << "Некорректное число" << endl;
        }
    }
}

void printArray(int* arr, int n) {
    cout << "[";
    for (int i = 0; i < n; i++) {
        if (i > 0) {
            cout << ", ";
        }
        cout << arr[i];
    }
    cout << "]" << endl;
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    int arraySize = readInt("Введите размер массива: ");
    if (arraySize <= 0) {
        cout << "Размер массива должен быть положительным" << endl;
        return 1;
    }

    int* array = new int[arraySize];
    for (int i = 0; i < arraySize; i++) {
        array[i] = 0;
    }

    int numMarkers = readInt("Введите количество потоков marker: ");
    if (numMarkers <= 0) {
        cout << "Количество маркеров должно быть положительным" << endl;
        delete[] array;
        return 1;
    }

    CRITICAL_SECTION cs;
    InitializeCriticalSection(&cs);

    HANDLE startEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (startEvent == NULL) {
        cout << "Не удалось создать событие запуска" << endl;
        DeleteCriticalSection(&cs);
        delete[] array;
        return 1;
    }

    vector<MarkerData*> markersData(numMarkers);
    vector<HANDLE> markerThreads(numMarkers);
    vector<HANDLE> cannotContinueEvents(numMarkers);

    for (int i = 0; i < numMarkers; i++) {
        markersData[i] = new MarkerData();
        markersData[i]->index = i + 1;
        markersData[i]->array = array;
        markersData[i]->arraySize = arraySize;
        markersData[i]->startEvent = startEvent;
        markersData[i]->cannotContinueEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
        markersData[i]->continueEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
        markersData[i]->terminateFlag = false;
        markersData[i]->cs = &cs;

        cannotContinueEvents[i] = markersData[i]->cannotContinueEvent;

        markerThreads[i] = CreateThread(NULL, 0, markerThread, markersData[i], 0, NULL);
        if (markerThreads[i] == NULL) {
            cout << "Не удалось создать поток marker " << i + 1 << endl;
            for (int j = 0; j <= i; j++) {
                CloseHandle(markersData[j]->cannotContinueEvent);
                CloseHandle(markersData[j]->continueEvent);
                delete markersData[j];
            }
            CloseHandle(startEvent);
            DeleteCriticalSection(&cs);
            delete[] array;
            return 1;
        }
    }

    cout << "Запуск всех потоков marker..." << endl;
    SetEvent(startEvent);

    int remainingThreads = numMarkers;
    vector<bool> threadFinished(numMarkers, false);

    while (remainingThreads > 0) {
        vector<HANDLE> activeEvents;
        for (int i = 0; i < numMarkers; i++) {
            if (!threadFinished[i]) {
                activeEvents.push_back(cannotContinueEvents[i]);
            }
        }

        WaitForMultipleObjects((DWORD)activeEvents.size(), activeEvents.data(), TRUE, INFINITE);

        cout << "Массив: ";
        printArray(array, arraySize);

        int terminateIndex = readInt("Введите номер потока marker для завершения (1-based): ");
        if (terminateIndex < 1 || terminateIndex > numMarkers || threadFinished[terminateIndex - 1]) {
            cout << "Некорректный номер потока" << endl;
            for (int i = 0; i < numMarkers; i++) {
                if (!threadFinished[i]) {
                    markersData[i]->terminateFlag = false;
                    SetEvent(markersData[i]->continueEvent);
                }
            }
            continue;
        }

        int idx = terminateIndex - 1;
        markersData[idx]->terminateFlag = true;
        SetEvent(markersData[idx]->continueEvent);

        WaitForSingleObject(markerThreads[idx], INFINITE);
        threadFinished[idx] = true;
        remainingThreads--;

        cout << "Массив после завершения потока " << terminateIndex << ": ";
        printArray(array, arraySize);

        for (int i = 0; i < numMarkers; i++) {
            if (!threadFinished[i]) {
                markersData[i]->terminateFlag = false;
                SetEvent(markersData[i]->continueEvent);
            }
        }
    }

    for (int i = 0; i < numMarkers; i++) {
        CloseHandle(markerThreads[i]);
        CloseHandle(markersData[i]->cannotContinueEvent);
        CloseHandle(markersData[i]->continueEvent);
        delete markersData[i];
    }
    CloseHandle(startEvent);
    DeleteCriticalSection(&cs);
    delete[] array;

    cout << "Все потоки завершены. Завершение программы." << endl;
    return 0;
}