#ifndef PENDING_H
#define PENGING_H
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include "project_def.h"
#include "Base/Route.h"
#include <time.h>
typedef struct Pending Pending;
typedef struct Pendings Pendings;
typedef enum PendingType {
    PENDING_TYPE_WAN = 0,
    PENDING_TYPE_LAN = 1,
} PendingType;
struct Pending {
    unsigned char buf[1600];
    uint32_t ip;
    uint16_t len : 15;
    uint16_t vaild : 1;
    PendingType type;
    struct timespec ts;
};
struct Pendings {
    Pending pending[PENDING_MAX];
    int pending_count;
};
int Pending_Init(Pendings *pendings);
int Pending_Insert(Pendings *pendings, uint32_t ip, unsigned char *buf, size_t len, PendingType type);
int Pending_LRU(Pendings *pendings);
#endif