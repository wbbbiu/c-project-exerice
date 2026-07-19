#include "Func/ArpFunc.h"
static char buf[1600];

void Write_Mac_Header(struct ethhdr *mac_header, uint8_t *des_mac, uint8_t *src_mac)
{
    memcpy(mac_header->h_source, src_mac, sizeof(uint8_t) * 6);
    memcpy(mac_header->h_dest, des_mac, sizeof(uint8_t) * 6);
    mac_header->h_proto = htons(ETH_P_ARP);
}
// 填入这个arp包的固定参数
void Write_Arp_Header(struct arphdr *arp_header, uint16_t op_type)
{
    // 配置固定参数
    arp_header->ar_hrd = htons(1);
    arp_header->ar_pro = htons(ETH_P_IP);
    arp_header->ar_hln = 6;
    arp_header->ar_pln = 4;
    arp_header->ar_op = htons(op_type);
}
void Write_Arp_Payload(char *buf, uint8_t *src_mac, uint32_t src_ip, uint32_t des_ip, uint8_t *des_mac)
{
    memcpy(buf, src_mac, sizeof(uint8_t) * 6);
    src_ip = htonl(src_ip);
    memcpy(buf + 6, &src_ip, 4);

    memcpy(buf + 10, des_mac, sizeof(uint8_t) * 6);
    des_ip = htonl(des_ip);
    memcpy(buf + 16, &des_ip, sizeof(uint32_t));
}
// 发送请求这个某个ip的Arp请求报文,需要使用和目标ip是同一子网的网卡发送
int Arp_Request_Send(Route *route, uint32_t ip)
{
    memset(buf, 0, sizeof(buf));
    int des_index = -1;
    // 找出和目标ip同子网的网卡发送
    for (int i = 0; i < route->iface_count; i++) {
        if ((ip & route->infos[i].mask) == (route->infos[i].ip & route->infos[i].mask)) {
            des_index = i;
            break;
        }
    }
    if (des_index == -1) {
#if TEST_DEBUG
        printf("arp请求中该ip:%d不属于本路由器\n", ip);
#endif
        return -1;
    }
    // 以太网头部构建
    struct ethhdr *header = (struct ethhdr *)buf;
    unsigned char boradcast_mac[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff}; // 目的是广播mac
    Write_Mac_Header(header, boradcast_mac, route->infos[des_index].mac);

    // arp头构建
    struct arphdr *arp_header = (struct arphdr *)(buf + 14);
    Write_Arp_Header(arp_header, ArpOpRequest);
    // 数据构建,发送mac是这个网卡的mac,接受mac是广播mac
    // 因为这个arp广播地址000000,所以需要设置为0
    memset(boradcast_mac, 0, sizeof(boradcast_mac));
    Write_Arp_Payload(buf + 22, route->infos[des_index].mac, route->infos[des_index].ip, ip, boradcast_mac);

    int send_len = Route_SendARPMsg(route, boradcast_mac, &route->infos[des_index], buf, 42);
    if (send_len != 42) {
#if TEST_DEBUG
        printf("arp请求发送失败\n");
#endif
        ERROR(ERR_OPT, "发送出现问题");
        return -1;
    } else {
#if TEST_DEBUG
        printf("arp请求发送成功\n");
        printf("\n");
#endif
    }
    return send_len;
}