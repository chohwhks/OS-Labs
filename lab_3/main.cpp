#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <cstdlib>
using namespace std;

const int NO_COMMAND = 0;
const int CONTINUE = 1;
const int STOP = 2;

vector<int> arr;
int arraySize = 0;

mutex mtx;
condition_variable cv;
bool startFlag = false;

vector<int> blocked;
vector<int> command;
vector<int> active;

void sleepMs(int ms) {
    this_thread::sleep_for(chrono::milliseconds(ms));
}

void printArray() {
    for (int i = 0; i < arraySize; i++) {
        cout << arr[i] << " ";
    }
    cout << endl;
}

void marker(int id) {
    {
        unique_lock<mutex> lock(mtx);
        while (!startFlag) {
            cv.wait(lock);
        }
        srand(id);
    }

    vector<int> myCells;

    while (true) {
        unique_lock<mutex> lock(mtx);

        int index = rand() % arraySize;

        if (arr[index] == 0) {
            sleepMs(5);
            arr[index] = id;
            sleepMs(5);
            myCells.push_back(index);
        } else {
            cout << "Поток marker №" << id
                 << ": помечено элементов = " << myCells.size()
                 << ", нельзя пометить элемент с индексом " << index << endl;

            blocked[id] = 1;
            cv.notify_all();

            while (command[id] == NO_COMMAND) {
                cv.wait(lock);
            }

            int received = command[id];
            command[id] = NO_COMMAND;

            if (received == STOP) {
                for (int cell : myCells) {
                    arr[cell] = 0;
                }
                return;
            }
        }
    }
}

bool allActiveMarkersBlocked(int count) {
    for (int id = 1; id <= count; id++) {
        if (active[id] == 1 && blocked[id] == 0) {
            return false;
        }
    }
    return true;
}

int readPositiveNumber(const char* text) {
    int number = 0;
    while (number <= 0) {
        cout << text;
        cin >> number;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            number = 0;
        }
    }
    return number;
}

int askMarkerNumber(int count) {
    while (true) {
        int number = 0;
        cout << "Введите номер потока marker, который нужно завершить: ";
        cin >> number;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
        } else if (number >= 1 && number <= count && active[number] == 1) {
            return number;
        }
        cout << "Такого активного потока нет, попробуйте еще раз" << endl;
    }
}

int main() {
    arraySize = readPositiveNumber("Введите размер массива: ");
    arr.assign(arraySize, 0);

    int markerCount = readPositiveNumber("Введите количество потоков marker: ");
    blocked.assign(markerCount + 1, 0);
    command.assign(markerCount + 1, NO_COMMAND);
    active.assign(markerCount + 1, 1);

    vector<thread> threads(markerCount + 1);
    for (int id = 1; id <= markerCount; id++) {
        threads[id] = thread(marker, id);
    }

    {
        lock_guard<mutex> lock(mtx);
        startFlag = true;
    }
    cv.notify_all();

    int remaining = markerCount;

    while (remaining > 0) {
        int chosen;

        {
            unique_lock<mutex> lock(mtx);

            while (!allActiveMarkersBlocked(markerCount)) {
                cv.wait(lock);
            }

            printArray();

            chosen = askMarkerNumber(markerCount);

            command[chosen] = STOP;
            cv.notify_all();
        }

        threads[chosen].join();

        {
            lock_guard<mutex> lock(mtx);

            active[chosen] = 0;
            remaining--;

            printArray();

            for (int id = 1; id <= markerCount; id++) {
                if (active[id] == 1) {
                    blocked[id] = 0;
                    command[id] = CONTINUE;
                }
            }
            cv.notify_all();
        }
    }

    return 0;
}