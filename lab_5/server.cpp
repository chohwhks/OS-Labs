#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <pthread.h>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "common.h"

using namespace std;

string fileName;
int recordCount;
vector<pthread_rwlock_t> recordLocks;
mutex fileMutex;

void runClientWindow(int id) {
    char dir[1024];
    getcwd(dir, sizeof(dir));
    string script = "tell application \"Terminal\" to do script \"cd \\\"" + string(dir) + "\\\" && ./client " + to_string(id) + "\"";
    system(("osascript -e '" + script + "'").c_str());
}

void printFile(const string& fileName) {
    ifstream in(fileName, ios::binary);
    employee emp;
    cout << "\n--- Содержимое файла ---" << endl;
    while (in.read((char*)&emp, sizeof(emp))) {
        cout << "ID: " << emp.num << " | Имя: " << emp.name << " | Часы: " << emp.hours << endl;
    }
    cout << "------------------------\n" << endl;
    in.close();
}

void handleClient(int id) {
    string reqPipe = "/tmp/lab5_req_" + to_string(id);
    string respPipe = "/tmp/lab5_resp_" + to_string(id);

    int reqFd = open(reqPipe.c_str(), O_RDONLY);
    int respFd = open(respPipe.c_str(), O_WRONLY);

    Request req;
    while (read(reqFd, &req, sizeof(req)) > 0 && req.type != 0) {
        int idx = -1;
        employee emp;

        fileMutex.lock();
        ifstream in(fileName, ios::binary);
        for (int i = 0; i < recordCount; i++) {
            in.read((char*)&emp, sizeof(emp));
            if (emp.num == req.empNum) {
                idx = i;
                break;
            }
        }
        in.close();
        fileMutex.unlock();

        if (idx == -1) {
            Response resp = {false, {}};
            write(respFd, &resp, sizeof(resp));
            continue;
        }

        if (req.type == 1) {
            pthread_rwlock_wrlock(&recordLocks[idx]);

            fileMutex.lock();
            ifstream f(fileName, ios::binary);
            f.seekg(idx * sizeof(employee));
            f.read((char*)&emp, sizeof(emp));
            f.close();
            fileMutex.unlock();

            Response resp = {true, emp};
            write(respFd, &resp, sizeof(resp));

            read(reqFd, &req, sizeof(req));
            if (req.type == 3) {
                fileMutex.lock();
                fstream out(fileName, ios::in | ios::out | ios::binary);
                out.seekp(idx * sizeof(employee));
                out.write((char*)&req.emp, sizeof(employee));
                out.close();
                fileMutex.unlock();
            }
            pthread_rwlock_unlock(&recordLocks[idx]);
        } else if (req.type == 2) {
            pthread_rwlock_rdlock(&recordLocks[idx]);

            fileMutex.lock();
            ifstream f(fileName, ios::binary);
            f.seekg(idx * sizeof(employee));
            f.read((char*)&emp, sizeof(emp));
            f.close();
            fileMutex.unlock();

            Response resp = {true, emp};
            write(respFd, &resp, sizeof(resp));

            read(reqFd, &req, sizeof(req));
            pthread_rwlock_unlock(&recordLocks[idx]);
        }
    }

    close(reqFd);
    close(respFd);
    unlink(reqPipe.c_str());
    unlink(respPipe.c_str());
}

int main() {
    system("g++ client.cpp -o client");

    cout << "Имя файла: ";
    cin >> fileName;
    cout << "Количество записей: ";
    cin >> recordCount;

    ofstream out(fileName, ios::binary);
    for (int i = 0; i < recordCount; i++) {
        employee emp;
        cout << "Сотрудник " << i + 1 << " (ID Имя Часы): ";
        cin >> emp.num >> emp.name >> emp.hours;
        out.write((char*)&emp, sizeof(emp));
    }
    out.close();

    printFile(fileName);

    recordLocks.resize(recordCount);
    for (int i = 0; i < recordCount; i++) {
        pthread_rwlock_init(&recordLocks[i], NULL);
    }

    int clientCount;
    cout << "Количество клиентов: ";
    cin >> clientCount;

    vector<thread> threads;
    for (int i = 0; i < clientCount; i++) {
        string reqPipe = "/tmp/lab5_req_" + to_string(i);
        string respPipe = "/tmp/lab5_resp_" + to_string(i);
        unlink(reqPipe.c_str());
        unlink(respPipe.c_str());
        mkfifo(reqPipe.c_str(), 0666);
        mkfifo(respPipe.c_str(), 0666);

        runClientWindow(i);
        threads.emplace_back(handleClient, i);
    }

    for (auto& t : threads) {
        t.join();
    }

    printFile(fileName);

    string s;
    cout << "Готово. Введите любой символ для выхода: ";
    cin >> s;
    return 0;
}
