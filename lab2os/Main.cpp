#include <windows.h>
#include <iostream>
#include <string>

using namespace std;

struct ThreadData {
    int* array;
    int size;
    double average;
};

DWORD WINAPI minMaxThread(LPVOID lpParam);
DWORD WINAPI averageThread(LPVOID lpParam);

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
                cout << "Не целое число" << endl;
                continue;
            }

            return value;
        }
        catch (...) {
            cout << "Не целое число" << endl;
        }
    }
}

int findMinIndex(int* arr, int n) {
    int minIndex = 0;
    for (int i = 1; i < n; i++) {
        if (arr[i] < arr[minIndex]) {
            minIndex = i;
        }
    }
    return minIndex;
}

int findMaxIndex(int* arr, int n) {
    int maxIndex = 0;
    for (int i = 1; i < n; i++) {
        if (arr[i] > arr[maxIndex]) {
            maxIndex = i;
        }
    }
    return maxIndex;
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
    setlocale(LC_ALL, "Russian");

    int n = readInt("Введите размерность массива: ");
    if (n <= 0) {
        cout << "Размерность должна быть больше нуля" << endl;
        return 1;
    }

    int* array = new int[n];
    for (int i = 0; i < n; i++) {
        string prompt = "Элемент [" + to_string(i) + "]: ";
        array[i] = readInt(prompt.c_str());
    }

    cout << "Исходный массив: ";
    printArray(array, n);

    ThreadData data;
    data.array = array;
    data.size = n;
    data.average = 0.0;

    HANDLE hMinMax = CreateThread(NULL, 0, minMaxThread, &data, 0, NULL);
    HANDLE hAverage = CreateThread(NULL, 0, averageThread, &data, 0, NULL);

    if (hMinMax == NULL || hAverage == NULL) {
        cout << "Ошибка создания потоков" << endl;
        delete[] array;
        return 1;
    }

    WaitForSingleObject(hMinMax, INFINITE);
    WaitForSingleObject(hAverage, INFINITE);

    CloseHandle(hMinMax);
    CloseHandle(hAverage);

    int minIndex = findMinIndex(array, n);
    int maxIndex = findMaxIndex(array, n);

    int averageInt = (int)(data.average + 0.5);

    array[minIndex] = averageInt;
    array[maxIndex] = averageInt;

    cout << "Измененный массив: ";
    printArray(array, n);

    delete[] array;
    return 0;
}