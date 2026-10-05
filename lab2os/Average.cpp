#include <windows.h>
#include <iostream>
#include "ThreadData.h"

using namespace std;

DWORD WINAPI averageThread(LPVOID lpParam) {
    ThreadData* data = (ThreadData*)lpParam;
    int* arr = data->array;
    int n = data->size;

    long long sum = 0;
    for (int i = 0; i < n; i++) {
        sum += arr[i];
        Sleep(12);
    }

    data->average = (double)sum / n;
    cout << "Среднее арифметическое: " << data->average << endl;

    return 0;
}