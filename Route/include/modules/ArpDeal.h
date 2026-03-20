#ifndef ARP_DEAL_H
#define ARP_DEAL_H
#include<netinet/if_ether.h>
#include<net/if_arp.h>
#include<net/if.h>
#include <linux/if_packet.h> 
#include"base/RowSocket.h"
#include"base/MacHash.h"
//处理这个Arp请求报文负责回复
void Arp_Request_Deal(RowSocket *row,ArpHash *hash,char *data);
//处理这个Arp响应报文记录并记录，r对于如果是新插入的我们需要返回ip判断是否有未完成的包
uint32_t Arp_Response_Deal(RowSocket *row,ArpHash *hash,char *data);
//发送请求这个某个ip的Arp请求报文
void Arp_Request_Send(RowSocket *row,uint32_t ip);
#endif
