#ifndef PACKET_MODIFY_H
#define PACKET_MODIFY_H
#include <stdint.h>
#include <netinet/ip.h> // Linux 系统
// 改源/目的MAC，MAC头没有校验和，不需要额外处理
void modify_MacHeader(unsigned char *buf, unsigned char *src_mac, unsigned char *dst_mac);
// 改源IP、目的IP、TTL，重算IP头自己的checksum(只覆盖IP头本身)
void modify_IPHeader(unsigned char *buf, uint32_t new_src_ip, uint32_t new_dst_ip);
// 改端口，用改写后的新IP构造伪首部，重算TCP checksum(覆盖伪首部+TCP头+data)
void modify_TCPHeader(unsigned char *buf, uint16_t port_src, uint16_t port_dst, struct iphdr *ip_header);
// 改端口，同样需要新IP构造伪首部，重算UDP checksum(覆盖伪首部+UDP头+data)
void modify_UDPHeader(unsigned char *buf, uint16_t port_src, uint16_t port_dst, struct iphdr *ip_header);
// 改Identifier，重算ICMP checksum(不需要伪首部，只覆盖ICMP头+data)
void modify_ICMPHeader(unsigned char *buf, uint16_t new_id, uint16_t icmp_len);

#endif