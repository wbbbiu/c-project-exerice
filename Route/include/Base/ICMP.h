#ifndef ICMP_H
#define ICMP_H
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdint.h>
#include "project_def.h"
#include <time.h>
/*
此处因为这个ICMP是这个网络层协议是不映射到端口的但是如果尝试去ping这个公网的主机的时候
这个公网需要回复,回复的这个映射就是映射到某一个端口,然后这个地方需要映射到这个ip
也就是这个地方是LAN(ip)<->WAN(port)
*/
typedef struct ICMPNode {
    // 路由器的id
    uint16_t id;
    // 内网的ip:id
    uint64_t lan_key;
    struct timespec ts;
} ICMPNode;
typedef struct ICMPHash {
    uint8_t used_count;
    ICMPNode icmps[20];
} ICMPHash;

int ICMP_insert(ICMPHash *hash, uint32_t ip, uint16_t id);
// 根据port查询ip,公网回复的时候需要根据port查询ip
uint64_t WAN_ICMP_query(ICMPHash *hash, uint16_t port);
// 根据ip查询port,内网发起的时候需要根据ip绑定port
uint16_t LAN_ICMP_Query(ICMPHash *hash, uint32_t ip, uint16_t id);
int ICMP_lru(ICMPHash *hash);
int ICMP_init(ICMPHash *hash);
#endif