#ifndef CONTEXT_H
#define CONTEXT_H
#include"base/Pending.h"
#include"base/MacHash.h"
#include"base/RowSocket.h"
#include"modules/ArpDeal.h"
#include"modules/JudgeType.h"
#include"modules/Transmit.h"
#include"base/BackList.h"
#include"modules/Cmd.h"
#include"base/NAT.h"
typedef struct RouteContext{
    RowSocket rowsoc;
    ArpHash hash;
    Pendings pendings;
    BackList list;
}RouteContext;
RouteContext *CreateRouteContext();
void CloseRouteContext(RouteContext **context);
#endif