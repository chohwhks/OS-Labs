#include <iostream>
#include <string>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include "common.h"

using namespace std;

int main(int argc, char* argv[]) {
    int id = atoi(argv[1]);
    int reqFd = open(("/tmp/lab5_req_" + to_string(id)).c_str(), O_WRONLY);
    int respFd = open(("/tmp/lab5_resp_" + to_string(id)).c_str(), O_RDONLY);

    cout << "Client " << id << " готов." << endl;

    while (true) {
        int cmd;
        cout << "\n1 - изменить, 2 - прочитать, 0 - выход: ";
        cin >> cmd;

        if (cmd == 0) {
            Request req = {id, 0, 0, {}};
            write(reqFd, &req, sizeof(req));
            break;
        }

        int empNum;
        cout << "Введите ID сотрудника: ";
        cin >> empNum;

        Request req = {id, cmd, empNum, {}};
        cout << "Ожидание доступа..." << endl;
        write(reqFd, &req, sizeof(req));

        Response resp;
        read(respFd, &resp, sizeof(resp));

        if (!resp.found) {
            cout << "Не найдено!" << endl;
            continue;
        }

        cout << "Запись: " << resp.emp.num << " " << resp.emp.name << " " << resp.emp.hours << endl;

        if (cmd == 1) {
            cout << "Новое имя и часы: ";
            cin >> resp.emp.name >> resp.emp.hours;

            int save;
            cout << "1 - сохранить на сервере, 0 - отменить: ";
            cin >> save;

            Request rel = {id, save == 1 ? 3 : 4, empNum, resp.emp};
            write(reqFd, &rel, sizeof(rel));
        } else {
            int done;
            cout << "Введите 1 чтобы завершить чтение: ";
            cin >> done;

            Request rel = {id, 4, empNum, {}};
            write(reqFd, &rel, sizeof(rel));
        }
    }

    close(reqFd);
    close(respFd);
    return 0;
}
