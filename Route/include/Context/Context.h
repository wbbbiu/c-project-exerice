#ifndef CONTEXT_H
#define CONTEXT_H
#include "Base/Pending.h"
#include "Base/MacHash.h"
#include "Base/Route.h"
#include "Modules/ArpDeal.h"
#include "Func/JudgeType.h"
#include "Base/BackList.h"
#include "Modules/Cmd.h"
#include "Base/NAT.h"
#include "Base/ICMP.h"
typedef struct RouteContext {
    Route route;
    ArpHash hash;
    Pendings pendings;
    BackList list;
    NAT nat;
    ICMPHash icmp_hash;
} RouteContext;
RouteContext *CreateRouteContext(char *network);
void CloseRouteContext(RouteContext **context);
#endif