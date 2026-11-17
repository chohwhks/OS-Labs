#ifndef COMMON_H
#define COMMON_H

const int MSG_SIZE = 20;

const char* MUTEX_NAME = "/lab4_mutex";
const char* EMPTY_NAME = "/lab4_empty";
const char* FULL_NAME  = "/lab4_full";
const char* READY_NAME = "/lab4_ready";

struct Header {
    int capacity;
    int head;
    int tail;
};

#endif
