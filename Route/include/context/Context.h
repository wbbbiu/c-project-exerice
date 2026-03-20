#ifndef CONTEXT_H
#define CONTEXT_H
#include"base/Pending.h"
#include"base/MacHash.h"
#include"base/RowSocket.h"
#include"modules/ArpDeal.h"
#include"modules/JudgeType.h"
#include"modules/Transmit.h"
typedef struct RouteContext{
    RowSocket rowsoc;
    ArpHash hash;
    Pendings pendings;
}RouteContext;
RouteContext *CreateRouteContext();
void CloseRouteContext(RouteContext **context);
#endif