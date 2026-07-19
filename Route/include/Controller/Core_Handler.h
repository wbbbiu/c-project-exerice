#ifndef _CORE_HANDLER_H
#define _CORE_HANDLER_H
#include "Modules/ArpDeal.h"
#include "Modules/Cmd.h"
#include "Context/Context.h"
#include "Func/JudgeType.h"

int Arp_Handler(RouteContext *context, int type, unsigned char *buf, MacInfo *macinfo);
int WAN_IP_Handler(RouteContext *context, unsigned char *buf, int recv_len);
int LAN_IP_Handler(RouteContext *context, unsigned char *buf, int recv_len);
#endif