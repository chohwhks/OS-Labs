#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <fcntl.h>
#include <semaphore.h>
#include "common.h"

using namespace std;

int main(int argc, char* argv[]) {
    string fileName = argv[1];

    sem_t* mutex = sem_open(MUTEX_NAME, 0);
    sem_t* empty = sem_open(EMPTY_NAME, 0);
    sem_t* full  = sem_open(FULL_NAME, 0);
    sem_t* ready = sem_open(READY_NAME, 0);

    cout << "Sender запущен. Файл: " << fileName << endl;
    sem_post(ready);

    int cmd;
    while (true) {
        cout << "1 - отправить сообщение, 0 - выход: ";
        cin >> cmd;

        if (cmd == 0) {
            break;
        }
        if (cmd == 1) {
            string text;
            cout << "Введите сообщение (до 19 символов): ";
            cin.ignore();
            getline(cin, text);

            if (text.length() >= MSG_SIZE) {
                cout << "Слишком длинное сообщение!" << endl;
                continue;
            }

            sem_wait(empty);
            sem_wait(mutex);

            fstream file(fileName, ios::in | ios::out | ios::binary);
            Header h;
            file.read((char*)&h, sizeof(h));

            char msg[MSG_SIZE] = {0};
            strcpy(msg, text.c_str());

            file.seekp(sizeof(Header) + h.tail * MSG_SIZE);
            file.write(msg, MSG_SIZE);

            h.tail = (h.tail + 1) % h.capacity;
            file.seekp(0);
            file.write((char*)&h, sizeof(h));
            file.close();

            sem_post(mutex);
            sem_post(full);

            cout << "Отправлено!" << endl;
        }
    }

    sem_close(mutex);
    sem_close(empty);
    sem_close(full);
    sem_close(ready);

    return 0;
}
