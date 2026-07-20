#ifndef TRANSMIT_H
#define TRANSMIT_H
#include "Base/Route.h"
#include "Base/MacHash.h"
#include "Base/ICMP.h"
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include <netinet/ip_icmp.h>
#include "Context/Context.h"
#include "Func/JudgeType.h"

int LAN_Public_Transmit(RouteContext *route_context, unsigned char *data, size_t send_len);
int LAN_Private_Transmit(RouteContext *route_context, unsigned char *data, size_t send_len);
int WAN_Transmit(RouteContext *route_context, unsigned char *data, size_t send_len);
#endif