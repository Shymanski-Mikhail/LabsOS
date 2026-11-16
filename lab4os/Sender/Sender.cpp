#include "QueueCommon.h"
#include <iostream>
#include <fstream>
#include <string>
#include <limits>
#include <algorithm>

using namespace std;

struct SyncObjects {
    HANDLE mutex = NULL;
    HANDLE freeSlots = NULL;
    HANDLE messages = NULL;
    HANDLE ready = NULL;
    HANDLE shutdown = NULL;
};

bool OpenSyncObjects(const string& filename, SyncObjects& sync) {
    sync.mutex = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, MakeMutexName(filename).c_str());
    if (!sync.mutex) { cerr << "OpenMutex failed: " << GetLastError() << "\n" << flush; return false; }

    sync.freeSlots = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, MakeFreeSlotsSemName(filename).c_str());
    if (!sync.freeSlots) { cerr << "OpenSemaphore freeSlots failed: " << GetLastError() << "\n" << flush; return false; }

    sync.messages = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, MakeMessagesSemName(filename).c_str());
    if (!sync.messages) { cerr << "OpenSemaphore messages failed: " << GetLastError() << "\n" << flush; return false; }

    sync.ready = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, MakeReadySemName(filename).c_str());
    if (!sync.ready) { cerr << "OpenSemaphore ready failed: " << GetLastError() << "\n" << flush; return false; }

    sync.shutdown = OpenEventA(EVENT_ALL_ACCESS, FALSE, MakeShutdownEventName(filename).c_str());
    if (!sync.shutdown) { cerr << "OpenEvent shutdown failed: " << GetLastError() << "\n" << flush; return false; }

    return true;
}

void CloseSyncObjects(SyncObjects& sync) {
    if (sync.mutex) CloseHandle(sync.mutex);
    if (sync.freeSlots) CloseHandle(sync.freeSlots);
    if (sync.messages) CloseHandle(sync.messages);
    if (sync.ready) CloseHandle(sync.ready);
    if (sync.shutdown) CloseHandle(sync.shutdown);
}

int GetQueueCapacity(const string& filename) {
    ifstream fin(filename, ios::binary | ios::ate);
    if (!fin.is_open()) return -1;
    int fileSize = static_cast<int>(fin.tellg());
    fin.close();
    if (fileSize < HEADER_SIZE) return -1;
    return (fileSize - HEADER_SIZE) / MAX_MESSAGE_LENGTH;
}

bool WriteMessageToFile(const string& filename, int capacity, int& tail, const string& message) {
    fstream file(filename, ios::in | ios::out | ios::binary);
    if (!file.is_open()) return false;

    QueueHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (!file) { file.close(); return false; }

    if (header.tail != tail) {
        tail = header.tail;
    }

    int position = HEADER_SIZE + tail * MAX_MESSAGE_LENGTH;
    file.seekp(position);
    char record[MAX_MESSAGE_LENGTH]{};
    for (size_t i = 0; i < message.size(); ++i) {
        record[i] = message[i];
    }
    file.write(record, MAX_MESSAGE_LENGTH);
    if (!file) { file.close(); return false; }

    tail = (tail + 1) % capacity;
    header.tail = tail;
    file.seekp(0);
    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    if (!file) { file.close(); return false; }

    file.close();
    return true;
}

int main(int argc, char* argv[]) {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "Russian");
    cin.tie(nullptr);

    if (argc < 2) {
        cerr << "Использование: Sender.exe <filename>\n" << flush;
        return 1;
    }

    string filename = argv[1];
    int capacity = GetQueueCapacity(filename);
    if (capacity <= 0) {
        cerr << "Некорректный файл очереди\n" << flush;
        return 1;
    }

    SyncObjects sync;
    if (!OpenSyncObjects(filename, sync)) {
        CloseSyncObjects(sync);
        return 1;
    }

    cout << "Sender подключился к очереди \"" << filename << "\" (ёмкость: " << capacity << ")\n" << flush;

    if (!ReleaseSemaphore(sync.ready, 1, NULL)) {
        cerr << "Ошибка сигнала готовности: " << GetLastError() << "\n" << flush;
        CloseSyncObjects(sync);
        return 1;
    }

    int tail = 0;
    while (true) {
        cout << "\n1 - отправить сообщение\n0 - выход\nВыбор: " << flush;
        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (choice == 0) break;
        if (choice != 1) continue;

        cout << "Введите сообщение (макс " << MAX_MESSAGE_LENGTH << " символов): " << flush;
        string message;
        cin >> message;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (message.size() >= MAX_MESSAGE_LENGTH) {
            cerr << "Сообщение слишком длинно!\n" << flush;
            continue;
        }

        HANDLE waitObjects[2] = { sync.freeSlots, sync.shutdown };
        DWORD waitResult = WaitForMultipleObjects(2, waitObjects, FALSE, INFINITE);
        if (waitResult == WAIT_OBJECT_0 + 1 || waitResult == WAIT_FAILED) {
            cout << "Получен сигнал завершения\n" << flush;
            break;
        }

        DWORD mutexResult = WaitForSingleObject(sync.mutex, INFINITE);
        if (mutexResult == WAIT_FAILED) {
            ReleaseSemaphore(sync.freeSlots, 1, NULL);
            break;
        }

        if (!WriteMessageToFile(filename, capacity, tail, message)) {
            ReleaseMutex(sync.mutex);
            ReleaseSemaphore(sync.freeSlots, 1, NULL);
            break;
        }

        ReleaseMutex(sync.mutex);
        ReleaseSemaphore(sync.messages, 1, NULL);

        cout << "Сообщение отправлено\n" << flush;
    }

    CloseSyncObjects(sync);
    cout << "Sender завершён\n" << flush;
    return 0;
}