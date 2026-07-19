#ifndef ARP_DEAL_H
#define ARP_DEAL_H
#include <netinet/if_ether.h>
#include <net/if_arp.h>
#include <net/if.h>
#include <linux/if_packet.h>
#include "Base/Route.h"
#include "Base/MacHash.h"
enum ArpOpType {
    ArpOpRequest = 1,
    ArpOpReply = 2,
};
/*
Arp如果是请求的话我们需要注意这个地方是广播发送的这个请求我们mac所以需要这个ip和网卡ip一致才回复
Arp如果是发起,那需要注意我们需要使用一张和这个目的ip是同一个子网的网卡
*/
// 处理这个Arp请求报文负责回复
int Arp_Request_Deal(Route *route, ArpHash *hash, unsigned char *data, MacInfo *macinfo);
/*
 *处理这个Arp响应报文记录并记录，如果解析有误会重新发送
 *返回值为0代表插入失败，为1代表更新，为1以外的值是插入成功的ip
 */
uint32_t Arp_Response_Deal(Route *route, ArpHash *hash, unsigned char *data);

#endif
