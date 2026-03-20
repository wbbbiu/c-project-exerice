#ifndef PENDING_H
#define PENGING_H
#define _POSIX_C_SOURCE 200809L
#include<stdint.h>
#include"project_def.h"
#include<time.h>
typedef struct Pending Pending;
typedef struct Pendings Pendings;
struct Pending{
    char buf[1600];
    uint32_t ip;
    uint16_t len:15;
    uint16_t vaild:1;
    struct timespec ts;
};
struct Pendings{
    Pending pending[PENDING_MAX];
    int pending_count;
};
int Pending_Init(Pendings *pendings);
int Pending_Insert(Pendings *pengings,uint32_t ip,char *buf,size_t len);
int Pending_LRU(Pendings *pengings);
#endif