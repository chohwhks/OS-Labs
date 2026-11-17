#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>
#include <semaphore.h>
#include "common.h"

using namespace std;

void runSenderWindow(string fileName) {
    char dir[1024];
    getcwd(dir, sizeof(dir));
    string script = "tell application \"Terminal\" to do script \"cd \\\"" + string(dir) + "\\\" && ./sender \\\"" + fileName + "\\\"\"";
    string cmd = "osascript -e '" + script + "'";
    system(cmd.c_str());
}

int main() {
    system("g++ sender.cpp -o sender");

    string fileName;
    int capacity;
    int senderCount;

    cout << "Имя бинарного файла: ";
    cin >> fileName;
    cout << "Количество записей в файле: ";
    cin >> capacity;

    ofstream out(fileName, ios::binary);
    Header h = {capacity, 0, 0};
    out.write((char*)&h, sizeof(h));
    char emptyMsg[MSG_SIZE] = {0};
    for (int i = 0; i < capacity; i++) {
        out.write(emptyMsg, MSG_SIZE);
    }
    out.close();

    sem_unlink(MUTEX_NAME);
    sem_unlink(EMPTY_NAME);
    sem_unlink(FULL_NAME);
    sem_unlink(READY_NAME);

    sem_t* mutex = sem_open(MUTEX_NAME, O_CREAT, 0644, 1);
    sem_t* empty = sem_open(EMPTY_NAME, O_CREAT, 0644, capacity);
    sem_t* full  = sem_open(FULL_NAME,  O_CREAT, 0644, 0);
    sem_t* ready = sem_open(READY_NAME, O_CREAT, 0644, 0);

    cout << "Количество процессов Sender: ";
    cin >> senderCount;

    for (int i = 0; i < senderCount; i++) {
        runSenderWindow(fileName);
    }

    cout << "Ожидание готовности всех Sender..." << endl;
    for (int i = 0; i < senderCount; i++) {
        sem_wait(ready);
    }
    cout << "Все Sender готовы!" << endl;

    int cmd;
    while (true) {
        cout << "1 - читать сообщение, 0 - выход: ";
        cin >> cmd;

        if (cmd == 0) {
            break;
        }
        if (cmd == 1) {
            sem_wait(full);
            sem_wait(mutex);

            fstream file(fileName, ios::in | ios::out | ios::binary);
            file.read((char*)&h, sizeof(h));

            char msg[MSG_SIZE];
            file.seekg(sizeof(Header) + h.head * MSG_SIZE);
            file.read(msg, MSG_SIZE);

            h.head = (h.head + 1) % h.capacity;
            file.seekp(0);
            file.write((char*)&h, sizeof(h));
            file.close();

            sem_post(mutex);
            sem_post(empty);

            cout << "Получено: " << msg << endl;
        }
    }

    sem_close(mutex);
    sem_close(empty);
    sem_close(full);
    sem_close(ready);

    sem_unlink(MUTEX_NAME);
    sem_unlink(EMPTY_NAME);
    sem_unlink(FULL_NAME);
    sem_unlink(READY_NAME);

    return 0;
}
