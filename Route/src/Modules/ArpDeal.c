#include "Modules/ArpDeal.h"
#include <netinet/if_ether.h>
#include "DebugTool.h"
#include "Func/ArpFunc.h"
static char buf[1600];
// 处理这个Arp请求报文负责回复,并记录
int Arp_Request_Deal(Route *route, ArpHash *hash, unsigned char *data, MacInfo *macinfo)
{
    // 读取出这个,广播的接受方ip,如果这个ip匹配我们的网卡才是发给我们的才记录和回复
    uint32_t reply_ip;
    memcpy(&reply_ip, data + 38, 4);
    reply_ip = ntohl(reply_ip);
    int reply_indx = -1;
    // 查看这个ip是否是我们的网卡
    for (int i = 0; i < route->iface_count; i++) {
        if (reply_ip == route->infos[i].ip) {
            reply_indx = i;
            break;
        }
    }
    if (reply_indx == -1) {
        printf("arp请求中该ip:%u不属于本路由器\n", reply_ip);
        return -1;
    }

    // 读取出这个发送方的ip和这个mac
    unsigned char des_mac[6];
    unsigned char *send_mac = (unsigned char *)&data[22];
    memcpy(des_mac, send_mac, sizeof(unsigned char) * 6); // 记录这个原mac
    uint32_t des_ip = ntohl(*((uint32_t *)&data[28]));    // 原ip
    hash->opt.Insert(hash, des_ip, send_mac);             // 记录

    // 发送的地址用网卡地址
    unsigned char src_mac[6];
    memcpy(src_mac, route->infos[reply_indx].mac, sizeof(uint8_t) * 6);
    uint32_t src_ip = reply_ip;

    // 以太网首部目的mac，原mac，协议类型
    struct ethhdr *mac_header = (struct ethhdr *)buf;
    Write_Mac_Header(mac_header, send_mac, src_mac);
    struct arphdr *arp_header = (struct arphdr *)(buf + 14);
    Write_Arp_Header(arp_header, ArpOpReply);
    Write_Arp_Payload(buf + 22, src_mac, src_ip, des_ip, des_mac);
    int send_len = Route_SendARPMsg(route, des_mac, &route->infos[reply_indx], buf, 42);
    if (send_len != 42) {
        ERROR(ERR_OPT, "发送出现问题");
        return -1;
    }
    return send_len;
}
// r这个arp回复,回复的话只需要确定是这个主机的响应,并记录这个mac和ip
uint32_t Arp_Response_Deal(Route *route, ArpHash *hash, unsigned char *data)
{
    uint32_t des_ip;
    // 提取出这个接受方信息进行判断是否是我们的网卡
    memcpy(&des_ip, data + 38, 4);
    des_ip = ntohl(des_ip);
    int des_index = -1;
    // 根据这个目标id找到这个接受网卡的下标
    for (int i = 0; i < route->iface_count; i++) {
        if (route->infos[i].ip == des_ip) {
            des_index = i;
            break;
        }
    }
    // 不需要回复因为不是这个主机的响应
    if (des_index == -1) {
        return 0;
    }
    // 如果是这个主机的响应,则记录这个mac和ip
    unsigned char *mac = (unsigned char *)(data + 22);
    uint32_t ip = ntohl(*((uint32_t *)(data + 28)));
    // 如果
    uint32_t ret = hash->opt.Insert(hash, ip, mac);
    if (ret < 0) {
        ERROR(ERR_OPT, "arpc缓存插入失败");
    }
    return ret;
}
