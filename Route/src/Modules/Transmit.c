#include "Modules/Transmit.h"
#include "DebugTool.h"
#include <netinet/ip.h> // Linux 系统
#include "Base/MacHash.h"
#include "Func/Packet_Modify.h"
#include "Base/Route.h"
#include "Base/NAT.h"
#include "Func/ArpFunc.h"
typedef struct L3_Modify_t {
    unsigned char *des_mac;
    unsigned char *src_mac;
    uint32_t des_ip;
    uint32_t src_ip;
} L3_Modify_t;
typedef struct L4_Modify_t {
    L3_Modify_t l3_modify;
    uint16_t des_port;
    uint16_t src_port;
} L4_Modify_t;
// 寻找发送网卡
static inline void Find_Send_Mac(Route *route, uint32_t des_ip, MacInfo **send_mac_info)
{
    for (int i = 0; i < route->iface_count; i++) {
        if ((route->infos[i].ip & route->infos[i].mask) == (des_ip & route->infos[i].mask)) {
            *send_mac_info = &route->infos[i];
            return;
        }
    }
    /* 不匹配任何本地子网，走WAN口(默认路由) */
    *send_mac_info = &route->infos[route->wan_i];
}
// 判断协议类型
static int protocol_type_judge(unsigned char *buf)
{
    struct iphdr ip_header;

    memcpy(&ip_header, buf + 14, sizeof(struct iphdr));
    if (ip_header.protocol == IPPROTO_TCP) {
        return TCP;
    } else if (ip_header.protocol == IPPROTO_UDP) {
        return UDP;
    } else if (ip_header.protocol == IPPROTO_ICMP) {
        return ICMP;
    }
    return NONE;
}
void TCP_Transmit(Route *route, unsigned char *data, size_t send_len, L4_Modify_t *l4_Modify_t)
{
    L3_Modify_t *l3_Modify_t = &l4_Modify_t->l3_modify;
    modify_MacHeader(data, l3_Modify_t->src_mac, l3_Modify_t->des_mac);
    modify_IPHeader(data + 14, l3_Modify_t->src_ip, l3_Modify_t->des_ip);
    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    modify_TCPHeader(data + 14 + ip_header.ihl * 4, l4_Modify_t->src_port, l4_Modify_t->des_port, &ip_header);
}
void UDP_Transmit(Route *route, unsigned char *data, size_t send_len, L4_Modify_t *l4_Modify_t)
{
    // 处理udp包
    L3_Modify_t *l3_Modify_t = &l4_Modify_t->l3_modify;
    modify_MacHeader(data, l3_Modify_t->src_mac, l3_Modify_t->des_mac);
    modify_IPHeader(data + 14, l3_Modify_t->src_ip, l3_Modify_t->des_ip);
    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    modify_UDPHeader(data + 14 + ip_header.ihl * 4, l4_Modify_t->src_port, l4_Modify_t->des_port, &ip_header);
}
void ICMP_Transmit(Route *route, unsigned char *data, size_t send_len, L3_Modify_t *l3_Modify_t, uint16_t route_id)
{
    // 处理icmp包
    modify_MacHeader(data, l3_Modify_t->src_mac, l3_Modify_t->des_mac);
    modify_IPHeader(data + 14, l3_Modify_t->src_ip, l3_Modify_t->des_ip);
    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    uint16_t icmp_len = ntohs(ip_header.tot_len) - ip_header.ihl * 4;
    modify_ICMPHeader(data + 14 + ip_header.ihl * 4, route_id, icmp_len);
}

int LAN_Public_l3_Transmit(RouteContext *route_context, MacInfo *send_mac_info, unsigned char *data,
                           L3_Modify_t *l3_modify_t, int send_len)
{
    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    // 拿出这个原本的目标ip就是本来的公网ip
    l3_modify_t->des_ip = ntohl(ip_header.daddr);
    // 路由器转发因此原ip换成路由器的
    l3_modify_t->src_ip = send_mac_info->ip;
    // 根据这个目标ip查询arp得到目标mac地址
    l3_modify_t->des_mac = ArpHash_Query(&route_context->hash, l3_modify_t->des_ip);
    if (!l3_modify_t->des_mac) {
#if TEST_DEBUG
        Pri_ip(l3_modify_t->des_ip);
#endif

        Pending_Insert(&route_context->pendings, l3_modify_t->des_ip, data, send_len, PENDING_TYPE_WAN);
        Arp_Request_Send(&route_context->route, l3_modify_t->des_ip);
        return 0;
    }
    // 路由器发送因此源mac地址是路由器的mac地址
    l3_modify_t->src_mac = send_mac_info->mac;
    return 1;
}
int LAN_Public_l4_Transmit(RouteContext *route_context, MacInfo *send_mac_info, unsigned char *data,
                           L4_Modify_t *l4_modify_t, int send_len)
{
    // 处理l4包,需要更改端口,并且和这个地方需要使用NAT映射获得路由器端口
    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    int pre_len = 14 + ip_header.ihl * 4;
    uint16_t des_port, src_port;
    // 取出目标端口,源端口
    memcpy(&src_port, data + pre_len, sizeof(uint16_t));
    src_port = ntohs(src_port);
    memcpy(&des_port, data + pre_len + sizeof(uint16_t), sizeof(uint16_t));
    des_port = ntohs(des_port);
    // 根据目标端口查询NAT映射表,获得路由器端口
    uint16_t send_port = LAN_query(&route_context->nat, ntohl(ip_header.saddr), src_port);
    l4_modify_t->des_port = des_port;
    l4_modify_t->src_port = send_port;
    // 获取这个原mac,原ip,目标ip,目标mac
    LAN_Public_l3_Transmit(route_context, send_mac_info, data, &l4_modify_t->l3_modify, send_len);
    return 1;
}
// lan向公网转发
int LAN_Public_Transmit(RouteContext *route_context, unsigned char *data, size_t send_len)
{
#ifdef TEST_DEBUG
    printf("LAN_Public_Transmit\n");
#endif
    if (send_len < 34) {
        return -1;
    }
    int transmit_type = protocol_type_judge(data);

    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    uint32_t src_ip = ntohl(ip_header.saddr);
    uint32_t des_ip = ntohl(ip_header.daddr);
    MacInfo *send_mac_info = NULL;
    Route *route = &route_context->route;
    Find_Send_Mac(route, des_ip, &send_mac_info);
    if (transmit_type == ICMP) {
        L3_Modify_t l3_modify_t;
        // 此处先修改这个icmp的id字段,取出这个原ip和这个id
        struct icmphdr icmp;
        memcpy(&icmp, data + 14 + ip_header.ihl * 4, sizeof(struct icmphdr));
        uint16_t id = icmp.un.echo.id;
        id = ntohs(id);
        uint16_t route_id = LAN_ICMP_Query(&route_context->icmp_hash, src_ip, id);
        if (!route_id) {

            return 0;
        }

        // 获取到这个原ip,原mac,目标ip,目标mac,用于这个ip包头和mac包头
        LAN_Public_l3_Transmit(route_context, send_mac_info, data, &l3_modify_t, send_len);
        ICMP_Transmit(route, data, send_len, &l3_modify_t, route_id);
        return Route_SendIPMsg(route, l3_modify_t.des_mac, send_mac_info, data, send_len);

    } else if (transmit_type == TCP || transmit_type == UDP) {
        L4_Modify_t l4_Modify_t;
        // 获取到这个原ip,原mac,目标ip,目标mac,还有目标端口,源端口
        LAN_Public_l4_Transmit(route_context, send_mac_info, data, &l4_Modify_t, send_len);

        if (transmit_type == TCP)
            TCP_Transmit(&route_context->route, data, send_len, &l4_Modify_t);
        else if (transmit_type == UDP)
            UDP_Transmit(&route_context->route, data, send_len, &l4_Modify_t);
        Route *route = &route_context->route;
        MacInfo *send_mac_info = NULL;
        Find_Send_Mac(route, l4_Modify_t.l3_modify.des_ip, &send_mac_info);
        return Route_SendIPMsg(route, l4_Modify_t.l3_modify.des_mac, send_mac_info, data, send_len);
    }

    return 0;
}
int LAN_Private_Transmit(RouteContext *route_context, unsigned char *data, size_t send_len)
{
    if (!route_context) {
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    uint32_t des_ip = ntohl(ip_header.daddr);
    uint32_t src_ip = ntohl(ip_header.saddr);
    unsigned char *des_mac = ArpHash_Query(&route_context->hash, des_ip);
    if (!des_mac) {
        printf("ip=%u not found\n", des_ip);
        ERROR(ERR_OPT, "无法转发路由器并未接入该网络");
        return 0;
    }
#if TEST_DEBUG
    printf("找到mac,触发LAN 内网转发\n");
    Pri_mac(des_mac);
#endif
    MacInfo *send_mac_info = NULL;
    Route *route = &route_context->route;
    Find_Send_Mac(route, des_ip, &send_mac_info);

    modify_MacHeader((unsigned char *)data, send_mac_info->mac, des_mac);
    modify_IPHeader((unsigned char *)data + 14, src_ip, des_ip);
    return Route_SendIPMsg(&route_context->route, des_mac, send_mac_info, data, send_len);
}
int WAN_L3_Transmit(RouteContext *route_context, MacInfo **send_mac_info, unsigned char *data, size_t send_len,
                    L3_Modify_t *l3_modify_t)
{
    // 处理l3包,需要更改源ip,目标ip,源mac,目标mac
    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    struct icmphdr icmp;
    memcpy(&icmp, data + 14 + ip_header.ihl * 4, sizeof(struct icmphdr));
    uint16_t id = icmp.un.echo.id;
    id = ntohs(id);
    uint64_t lan_key = WAN_ICMP_query(&route_context->icmp_hash, id);
    if (!lan_key) {
        return 0;
    }
    uint32_t des_ip = lan_key >> 16;
    uint16_t route_id = lan_key & 0xFFFF;

    unsigned char *des_mac = ArpHash_Query(&route_context->hash, des_ip);
    if (!des_mac) {
#if TEST_DEBUG
        Pri_ip(des_ip);
#endif
        Pending_Insert(&route_context->pendings, des_ip, data, send_len, PENDING_TYPE_WAN);
        Arp_Request_Send(&route_context->route, des_ip);
        return 0;
    }

    Find_Send_Mac(&route_context->route, des_ip, send_mac_info);
    unsigned char *src_mac = (*send_mac_info)->mac;
    l3_modify_t->des_ip = des_ip;
    l3_modify_t->src_ip = ntohl(ip_header.saddr);
    l3_modify_t->des_mac = des_mac;
    l3_modify_t->src_mac = src_mac;
    ICMP_Transmit(&route_context->route, data, send_len, l3_modify_t, route_id);
    return 1;
}
int WAN_L4_Transmit(RouteContext *route_context, MacInfo **send_mac_info, unsigned char *data, size_t send_len,
                    L4_Modify_t *l4_modify_t)
{
    struct iphdr ip_header;
    memcpy(&ip_header, data + 14, sizeof(struct iphdr));
    int pre_len = 14 + ip_header.ihl * 4;
    uint16_t des_port;
    // 目标端口也就是路由器端口
    memcpy(&des_port, data + pre_len + sizeof(uint16_t), sizeof(uint16_t));
    uint16_t src_port;
    memcpy(&src_port, data + pre_len, sizeof(uint16_t));
    src_port = ntohs(src_port);
    des_port = ntohs(des_port);
    uint64_t lan_key = WAN_query(&route_context->nat, des_port);
    if (!lan_key) {
        return 0;
    }
    uint32_t des_ip = lan_key >> 16;
    uint16_t nat_port = lan_key & 0xFFFF;
    unsigned char *des_mac = ArpHash_Query(&route_context->hash, des_ip);
    if (!des_mac) {
#if TEST_DEBUG
        Pri_ip(des_ip);
#endif
        Pending_Insert(&route_context->pendings, des_ip, data, send_len, PENDING_TYPE_WAN);
        Arp_Request_Send(&route_context->route, des_ip);
        return 0;
    }

    Find_Send_Mac(&route_context->route, des_ip, send_mac_info);
    uint32_t src_ip = ntohl(ip_header.saddr);
    unsigned char *src_mac = (*send_mac_info)->mac;
    l4_modify_t->des_port = nat_port;
    l4_modify_t->src_port = src_port;
    l4_modify_t->l3_modify.des_ip = des_ip;
    l4_modify_t->l3_modify.src_ip = src_ip;
    l4_modify_t->l3_modify.des_mac = des_mac;
    l4_modify_t->l3_modify.src_mac = src_mac;
    return 1;
}
int WAN_Transmit(RouteContext *route_context, unsigned char *data, size_t send_len)
{
    if (!route_context) {
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    if (send_len < 34) {
        return -1;
    }
    int transmit_type = protocol_type_judge(data);

    MacInfo *send_mac_info = NULL;
    if (transmit_type == ICMP) {
        L3_Modify_t l3_modify_t;
        if (!WAN_L3_Transmit(route_context, &send_mac_info, data, send_len, &l3_modify_t)) {
            return 0;
        }

        return Route_SendIPMsg(&route_context->route, l3_modify_t.des_mac, send_mac_info, data, send_len);
    } else if (transmit_type == TCP || transmit_type == UDP) {
        L4_Modify_t l4_modify_t;
        if (!WAN_L4_Transmit(route_context, &send_mac_info, data, send_len, &l4_modify_t)) {
            return 0;
        }
        if (transmit_type == TCP) {
            TCP_Transmit(&route_context->route, data, send_len, &l4_modify_t);
            return Route_SendIPMsg(&route_context->route, l4_modify_t.l3_modify.des_mac, send_mac_info, data, send_len);
        } else if (transmit_type == UDP) {
            UDP_Transmit(&route_context->route, data, send_len, &l4_modify_t);
            return Route_SendIPMsg(&route_context->route, l4_modify_t.l3_modify.des_mac, send_mac_info, data, send_len);
        }
    }
    return 0;
}
