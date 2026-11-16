#include "QueueCommon.h"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <limits>
#include <algorithm>

using namespace std;

int ReadPositiveInt(const char* prompt) {
    int value;
    while (true) {
        cout << prompt << flush;
        if (cin >> value && value > 0) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Некорректный ввод. Введите положительное число.\n" << flush;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string ReadFileName() {
    string name;
    cout << "Введите имя бинарного файла: " << flush;
    cin >> name;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return name;
}

bool CreateQueueFile(const string& filename, int capacity) {
    ofstream fout(filename, ios::out | ios::binary | ios::trunc);
    if (!fout.is_open()) {
        cerr << "Ошибка создания файла!\n" << flush;
        return false;
    }
    QueueHeader header{ 0, 0 };
    fout.write(reinterpret_cast<const char*>(&header), sizeof(header));
    char emptyRecord[MAX_MESSAGE_LENGTH]{};
    for (int i = 0; i < capacity; ++i) {
        fout.write(emptyRecord, MAX_MESSAGE_LENGTH);
    }
    if (!fout) {
        cerr << "Ошибка записи в файл!\n" << flush;
        return false;
    }
    fout.close();
    return true;
}

struct SyncObjects {
    HANDLE mutex = NULL;
    HANDLE freeSlots = NULL;
    HANDLE messages = NULL;
    HANDLE ready = NULL;
    HANDLE shutdown = NULL;
    HANDLE senderCountMutex = NULL;
    bool created = false;
};

bool CreateSyncObjects(const string& filename, int capacity, int senderCount, SyncObjects& sync) {
    sync.mutex = CreateMutexA(NULL, FALSE, MakeMutexName(filename).c_str());
    if (!sync.mutex) return false;

    sync.freeSlots = CreateSemaphoreA(NULL, capacity, capacity, MakeFreeSlotsSemName(filename).c_str());
    if (!sync.freeSlots) return false;

    sync.messages = CreateSemaphoreA(NULL, 0, capacity, MakeMessagesSemName(filename).c_str());
    if (!sync.messages) return false;

    sync.ready = CreateSemaphoreA(NULL, 0, senderCount, MakeReadySemName(filename).c_str());
    if (!sync.ready) return false;

    sync.shutdown = CreateEventA(NULL, TRUE, FALSE, MakeShutdownEventName(filename).c_str());
    if (!sync.shutdown) return false;

    sync.senderCountMutex = CreateMutexA(NULL, FALSE, MakeSenderCountMutexName(filename).c_str());
    if (!sync.senderCountMutex) return false;

    DWORD error = GetLastError();
    if (error == ERROR_ALREADY_EXISTS) {
        cerr << "Объекты синхронизации уже существуют от предыдущего запуска\n" << flush;
        return false;
    }

    sync.created = true;
    return true;
}

void CloseSyncObjects(SyncObjects& sync) {
    if (sync.mutex) CloseHandle(sync.mutex);
    if (sync.freeSlots) CloseHandle(sync.freeSlots);
    if (sync.messages) CloseHandle(sync.messages);
    if (sync.ready) CloseHandle(sync.ready);
    if (sync.shutdown) CloseHandle(sync.shutdown);
    if (sync.senderCountMutex) CloseHandle(sync.senderCountMutex);
}

bool LaunchSender(const string& filename, int senderId, PROCESS_INFORMATION& pi) {
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    string cmdLine = "Sender.exe " + filename;
    vector<char> cmd(cmdLine.begin(), cmdLine.end());
    cmd.push_back('\0');

    BOOL created = CreateProcessA(
        NULL, cmd.data(), NULL, NULL, FALSE,
        CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi
    );
    return created != FALSE;
}

bool ReadMessageFromFile(const string& filename, int capacity, int& head, string& message) {
    fstream file(filename, ios::in | ios::out | ios::binary);
    if (!file.is_open()) return false;

    QueueHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (!file) { file.close(); return false; }

    if (header.head != head) {
        head = header.head;
    }

    int position = HEADER_SIZE + head * MAX_MESSAGE_LENGTH;
    file.seekg(position);
    char record[MAX_MESSAGE_LENGTH]{};
    file.read(record, MAX_MESSAGE_LENGTH);
    if (!file) { file.close(); return false; }

    message = record;

    head = (head + 1) % capacity;
    header.head = head;
    file.seekp(0);
    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    if (!file) { file.close(); return false; }

    file.close();
    return true;
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "Russian");
    cin.tie(nullptr);

    string filename = ReadFileName();
    int capacity = ReadPositiveInt("Введите максимальное количество сообщений в очереди: ");
    if (!CreateQueueFile(filename, capacity)) return 1;

    int senderCount = ReadPositiveInt("Введите количество процессов Sender: ");

    SyncObjects sync;
    if (!CreateSyncObjects(filename, capacity, senderCount, sync)) {
        CloseSyncObjects(sync);
        return 1;
    }

    vector<HANDLE> senderProcesses;
    senderProcesses.reserve(senderCount);

    for (int i = 0; i < senderCount; ++i) {
        PROCESS_INFORMATION pi{};
        if (!LaunchSender(filename, i + 1, pi)) {
            cerr << "Ошибка запуска Sender " << i + 1 << "\n" << flush;
            SetEvent(sync.shutdown);
            for (HANDLE h : senderProcesses) {
                WaitForSingleObject(h, 5000);
                CloseHandle(h);
            }
            CloseSyncObjects(sync);
            return 1;
        }
        CloseHandle(pi.hThread);
        senderProcesses.push_back(pi.hProcess);
    }

    cout << "Ожидание готовности всех Sender...\n" << flush;
    for (int i = 0; i < senderCount; ++i) {
        HANDLE waitObjects[2] = { sync.ready, sync.shutdown };
        DWORD result = WaitForMultipleObjects(2, waitObjects, FALSE, INFINITE);
        if (result == WAIT_OBJECT_0 + 1 || result == WAIT_FAILED) {
            cerr << "Прервано ожидание готовности\n" << flush;
            SetEvent(sync.shutdown);
            for (HANDLE h : senderProcesses) {
                WaitForSingleObject(h, 5000);
                CloseHandle(h);
            }
            CloseSyncObjects(sync);
            return 1;
        }
    }
    cout << "Все Sender готовы\n" << flush;

    int head = 0;
    while (true) {
        cout << "\n1 - прочитать сообщение\n0 - выход\nВыбор: " << flush;
        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (choice == 0) break;
        if (choice != 1) continue;

        HANDLE waitObjects[2] = { sync.messages, sync.shutdown };
        DWORD waitResult = WaitForMultipleObjects(2, waitObjects, FALSE, INFINITE);
        if (waitResult == WAIT_OBJECT_0 + 1 || waitResult == WAIT_FAILED) {
            cout << "Завершение работы...\n" << flush;
            break;
        }

        DWORD mutexResult = WaitForSingleObject(sync.mutex, INFINITE);
        if (mutexResult == WAIT_FAILED) {
            ReleaseSemaphore(sync.messages, 1, NULL);
            break;
        }

        string message;
        if (!ReadMessageFromFile(filename, capacity, head, message)) {
            ReleaseMutex(sync.mutex);
            ReleaseSemaphore(sync.messages, 1, NULL);
            break;
        }

        ReleaseMutex(sync.mutex);
        ReleaseSemaphore(sync.freeSlots, 1, NULL);

        cout << "Получено: " << message << "\n" << flush;
    }

    cout << "Отправка сигнала завершения всем Sender...\n" << flush;
    SetEvent(sync.shutdown);

    cout << "Ожидание завершения процессов Sender...\n" << flush;
    for (HANDLE h : senderProcesses) {
        WaitForSingleObject(h, 5000);
        CloseHandle(h);
    }

    CloseSyncObjects(sync);
    cout << "Receiver завершён\n" << flush;
    return 0;
}