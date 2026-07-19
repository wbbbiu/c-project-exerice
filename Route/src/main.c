#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include "Context/Context.h"
#include "Controller/Core_Handler.h"
#include <netinet/ip.h>
#include "Func/ArpFunc.h"
#include "DebugTool.h"
#include "Modules/ArpDeal.h"
void *task(void *ptr)
{
    RouteContext *context = (RouteContext *)ptr;
    Start_Cmd(&context->list, &context->route);
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        printf("参数错误请给出wan网卡名\n");
        return -1;
    }
    char *network_card = argv[1];
    RouteContext *context = CreateRouteContext(network_card);
    pthread_t pfd;
    pthread_create(&pfd, NULL, task, (void *)context);
    while (1) {
        unsigned char buf[1600];
        int recv_len;
        MacInfo *macinfo;
        recv_len = Route_Read(&context->route, buf, sizeof(buf), &macinfo);
        if (recv_len <= 0) {
            continue;
        }
        PacketType type = Row_Type_Judeg(&context->route, &context->list, buf, recv_len);
        switch ((int)type) {
            case ARP_Request:
            case ARP_Response:
                Arp_Handler(context, type, buf, macinfo);
                break;
            case IP: {
#if TEST_DEBUG
                printf("触发网卡为%d\n", macinfo->id);
#endif
                if (macinfo->id == context->route.wan_index) {
                    WAN_IP_Handler(context, buf, recv_len);
                } else {
                    if (recv_len < 34)
                        continue;
                    struct iphdr ip_header = {0};
                    memcpy(&ip_header, buf + 14, sizeof(ip_header));
                    unsigned char *mac = ArpHash_Query(&context->hash, ntohl(ip_header.daddr));
                    if (mac == NULL) {
#if TEST_DEBUG
                        printf("IP触发类型为IP，没有arp缓存\n");
                        Pri_ip(ntohl(ip_header.daddr));
#endif
                        Arp_Request_Send(&context->route, ntohl(ip_header.daddr));
                        Pending_Insert(&context->pendings, ntohl(ip_header.daddr), buf, recv_len, PENDING_TYPE_LAN);
                    } else {
                        LAN_IP_Handler(context, buf, recv_len);
                    }
                }
            } break;
            default:
                break;
        }
    }
    CloseRouteContext(&context);
    pthread_join(pfd, NULL);
    return 0;
}
