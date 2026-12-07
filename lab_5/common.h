#ifndef COMMON_H
#define COMMON_H

struct employee {
    int num;
    char name[10];
    double hours;
};

struct Request {
    int clientId;
    int type;
    int empNum;
    employee emp;
};

struct Response {
    bool found;
    employee emp;
};



#endif
