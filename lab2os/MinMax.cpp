#include <windows.h>
#include <iostream>
#include "ThreadData.h"

using namespace std;

DWORD WINAPI minMaxThread(LPVOID lpParam) {
    ThreadData* data = (ThreadData*)lpParam;
    int* arr = data->array;
    int n = data->size;

    int minVal = arr[0];
    int maxVal = arr[0];

    for (int i = 1; i < n; i++) {
        if (arr[i] < minVal) {
            minVal = arr[i];
        }
        Sleep(7);

        if (arr[i] > maxVal) {
            maxVal = arr[i];
        }
        Sleep(7);
    }

    cout << "Минимальный элемент: " << minVal << endl;
    cout << "Максимальный элемент: " << maxVal << endl;

    return 0;
}