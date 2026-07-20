#ifndef ARP_FUNC_H
#define AR_FUNC_H
#include "Context/Context.h"
// 发送请求这个某个ip的Arp请求报文
int Arp_Request_Send(Route *route, uint32_t ip);
void Write_Mac_Header(struct ethhdr *mac_header, uint8_t *des_mac, uint8_t *src_mac);
void Write_Arp_Header(struct arphdr *arp_header, uint16_t op_type);
void Write_Arp_Payload(char *buf, uint8_t *src_mac, uint32_t src_ip, uint32_t des_ip, uint8_t *des_mac);

#endif
