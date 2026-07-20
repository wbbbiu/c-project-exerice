#include "Func/Packet_Modify.h"
#include <string.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include <netinet/ip_icmp.h>
struct pseudo_header {
    uint32_t source_address; // 源IP地址
    uint32_t dest_address;   // 目的IP地址
    uint8_t placeholder;     // 固定为0
    uint8_t protocol;        // IP协议号（TCP=6）
    uint16_t length;         // TCP头部长度 + 数据长度
};
static inline uint16_t checksum(uint16_t *buf, int len)
{
    uint32_t sum = 0;
    while (len > 1) {
        sum += *buf++;
        len -= 2;
    }
    if (len == 1) {
        sum += *(uint8_t *)buf;
    }
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);
    return ~sum;
}
static inline uint16_t l4_checksum(struct pseudo_header *pseudo_header, void *l4_header, int l4_header_len,
                                   unsigned char *data, int data_len)
{
    // 伪首部的校验和计算
    int len = sizeof(struct pseudo_header);
    uint16_t *buf = (uint16_t *)pseudo_header;
    uint32_t sum = 0;
    while (len > 1) {
        sum += *buf++;
        len -= 2;
    }
    if (len == 1) {
        sum += *(uint8_t *)buf;
    }

    // L4头的校验和计算
    len = l4_header_len;
    buf = (uint16_t *)l4_header;
    while (len > 1) {
        sum += *buf++;
        len -= 2;
    }
    if (len == 1) {
        sum += *(uint8_t *)buf;
    }

    // 负载内容校验和计算
    len = data_len;
    buf = (uint16_t *)data;
    while (len > 1) {
        sum += *buf++;
        len -= 2;
    }
    if (len == 1) {
        sum += *(uint8_t *)buf;
    }
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);
    return ~sum;
}
// 改源/目的MAC，MAC头没有校验和，不需要额外处理
void modify_MacHeader(unsigned char *buf, unsigned char *src_mac, unsigned char *dst_mac)
{
    memcpy(buf + 6, src_mac, 6);
    memcpy(buf, dst_mac, 6);
}
// 改源IP、目的IP、TTL，重算IP头自己的checksum(只覆盖IP头本身)
void modify_IPHeader(unsigned char *buf, uint32_t new_src_ip, uint32_t new_dst_ip)
{
    struct iphdr ip_header;
    memcpy(&ip_header, buf, sizeof(struct iphdr));
    ip_header.ttl = ip_header.ttl - 1;
    ip_header.saddr = htonl(new_src_ip);
    ip_header.daddr = htonl(new_dst_ip);
    ip_header.check = 0;
    ip_header.check = checksum((uint16_t *)&ip_header, ip_header.ihl * 4);
    memcpy(buf, &ip_header, sizeof(struct iphdr));
}
// 改端口，用改写后的新IP构造伪首部，重算TCP checksum(覆盖伪首部+TCP头+data)
void modify_TCPHeader(unsigned char *buf, uint16_t port_src, uint16_t port_dst, struct iphdr *ip_header)
{
    port_src = htons(port_src);
    port_dst = htons(port_dst);

    struct tcphdr tcp_header;
    memcpy(&tcp_header, buf, sizeof(struct tcphdr));
    memcpy(&tcp_header.th_sport, &port_src, 2);
    memcpy(&tcp_header.th_dport, &port_dst, 2);
    struct pseudo_header pseudo_header;
    pseudo_header.source_address = ip_header->saddr;
    pseudo_header.dest_address = ip_header->daddr;
    pseudo_header.placeholder = 0;
    pseudo_header.protocol = IPPROTO_TCP;
    pseudo_header.length = htons(ntohs(ip_header->tot_len) - ip_header->ihl * 4);
    tcp_header.check = 0;
    int header_len = tcp_header.th_off * 4;
    int data_len = ntohs(pseudo_header.length) - header_len;
    memcpy(buf, &tcp_header, sizeof(struct tcphdr));
    tcp_header.check = l4_checksum(&pseudo_header, buf, header_len, buf + header_len, data_len);
    memcpy(buf, &tcp_header, sizeof(struct tcphdr));
}
// 改端口，同样需要新IP构造伪首部，重算UDP checksum(覆盖伪首部+UDP头+data)
void modify_UDPHeader(unsigned char *buf, uint16_t port_src, uint16_t port_dst, struct iphdr *ip_header)
{
    port_src = htons(port_src);
    port_dst = htons(port_dst);
    struct udphdr udp_header;

    memcpy(&udp_header, buf, sizeof(struct udphdr));
    memcpy(&udp_header.uh_sport, &port_src, 2);
    memcpy(&udp_header.uh_dport, &port_dst, 2);
    struct pseudo_header pseudo_header;
    pseudo_header.source_address = ip_header->saddr;
    pseudo_header.dest_address = ip_header->daddr;
    pseudo_header.placeholder = 0;
    pseudo_header.protocol = IPPROTO_UDP;
    pseudo_header.length = htons(ntohs(ip_header->tot_len) - ip_header->ihl * 4);
    udp_header.check = 0;
    int header_len = sizeof(struct udphdr);
    int data_len = ntohs(udp_header.uh_ulen) - header_len;
    memcpy(buf, &udp_header, sizeof(struct udphdr));
    udp_header.check = l4_checksum(&pseudo_header, buf, header_len, buf + header_len, data_len);
    memcpy(buf, &udp_header, sizeof(struct udphdr));
}
// 改Identifier，重算ICMP checksum(不需要伪首部，只覆盖ICMP头+data)
void modify_ICMPHeader(unsigned char *buf, uint16_t new_id, uint16_t icmp_len)
{
    struct icmphdr icmp_header;
    memcpy(&icmp_header, buf, sizeof(struct icmphdr));
    icmp_header.un.echo.id = htons(new_id); // 别忘了字节序转换
    icmp_header.checksum = 0;
    memcpy(buf, &icmp_header, sizeof(struct icmphdr));
    icmp_header.checksum = checksum((uint16_t *)buf, icmp_len);
    memcpy(buf, &icmp_header, sizeof(struct icmphdr)); // 补上这行，写回buf
}
