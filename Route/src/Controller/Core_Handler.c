#include "Controller/Core_Handler.h"
#include "Modules/Transmit.h"
int WAN_IP_Handler(RouteContext *context, unsigned char *buf, int recv_len)
{
    return WAN_Transmit(context, buf, recv_len);
}
int LAN_IP_Handler(RouteContext *context, unsigned char *buf, int recv_len)
{
    struct iphdr ip_header;
    memcpy(&ip_header, buf + 14, sizeof(struct iphdr));
    uint32_t des_ip = ntohl(ip_header.daddr);
    MacInfo wan_mac = context->route.infos[context->route.wan_i];
    if ((des_ip & wan_mac.mask) == (wan_mac.ip & wan_mac.mask)) {
        return LAN_Public_Transmit(context, buf, recv_len);
    } else {
#if TEST_DEBUG
        printf("触发LAN 内网转发\n");
#endif
        return LAN_Private_Transmit(context, buf, recv_len);
    }
    return -1;
}
static inline void PendingTrigger(RouteContext *context, uint32_t ip)
{
    Pendings *pendings = &context->pendings;
    for (int i = 0; i < pendings->pending_count; i++) {
        if (ip == pendings->pending[i].ip) {
            if (pendings->pending[i].type == PENDING_TYPE_WAN) {
                WAN_IP_Handler(context, pendings->pending[i].buf, pendings->pending[i].len);
            } else {
                LAN_IP_Handler(context, pendings->pending[i].buf, pendings->pending[i].len);
            }
            pendings->pending[i] = pendings->pending[pendings->pending_count - 1];
            pendings->pending_count--;
            break;
        }
    }
}
int Arp_Handler(RouteContext *context, int type, unsigned char *buf, MacInfo *macinfo)
{

    int ret = 1;
    if (type == ARP_Request) {
#if TEST_DEBUG
        printf("Arp触发类型为ARP_Request\n");
#endif
        ret = Arp_Request_Deal(&context->route, &context->hash, buf, macinfo);
    } else if (type == ARP_Response) {
#if TEST_DEBUG
        printf("Arp触发类型为ARP_Response\n");
#endif
        // 响应解析失败返回0，成功如果是插入返回ip，如果是更新返回1
        ret = Arp_Response_Deal(&context->route, &context->hash, buf);
        if (ret == 0) {
            return -1;
        } else if (ret != 1) { // 代表是插入也就是一个新的arp信息记录了
#if TEST_DEBUG
            printf("触发PendingTrigger\n");
#endif
            // 检查一下是否有这个任务触发

            PendingTrigger(context, ret);
        }
    }
    return ret;
}
