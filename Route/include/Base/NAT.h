#ifndef NAT_H
#define NAT_H
#include <stdio.h>
#include <arpa/inet.h>
#include <stdint.h>
#include "project_def.h"
/*
 * NAT表
 * 用于记录外网端口和内网ip:port的映射关系,分别会有两张哈希表记录这个映射关系,
 * 一张从外网端口到内网ip:port的映射关系,一张从内网ip:port到外网端口的映射关系
 * 对于这个使用的这个port我们一开始就绑定在这个槽上,然后使用一个这个freelist管理空闲
 *需要这个port就去这个freelist中申请,所以对于这个port其实和槽的下标有关系能直接运算,不需要这个哈希
 *但是这个ip:port就没办法和这个槽或和这个路由器端口有数学关系只能建立这个桶哈希
 *Lan使用这个桶哈希,使用桶哈希而不是双哈希是因为这个地方我如果使用双哈希就会随机存储,根据这个key
 *但是在这个地方我们的存储位置是根据这个WAN->LAN的key来决定的所以这个地方我们使用者合格桶哈希只管理状态不决定存储位置
 *是建立这个管理索引
 */
typedef struct NATEntry {
    // 这个外网进来的时候查询的ip其实就是端口
    uint16_t Wan_;
    int next;
    int pre;
    // lan是桶哈希内部有这个链表
    int lan_pre;
    int lan_next;
    // 这个内网映射到路由器的key其实就是这个ip:port
    uint64_t Lan_;
} NATEntry;

typedef int LANHash;
typedef int WANHash;
typedef struct NAT {
    int used_c;
    NATEntry entrys[NAT_MAX];
    LANHash lanhash[NAT_MOD];
    // 空闲端口链表,获取的时候从这个里面获取
    int freelist;
    // 已使用的端口链表
    int buyslist;
    int buys_tail;
} NAT;
void NAT_init(NAT *nat);
// 外网转内网查询是这个端口映射这个ip:port
uint64_t WAN_query(NAT *nat, uint16_t port);
// 内网转外网查询是这个ip:port映射这个端口
uint16_t LAN_query(NAT *nat, uint32_t ip, uint16_t port);
// 当这个内网想使用这个NAT的时候,需要先申请一个端口,然后将这个端口和这个ip:port映射起来
uint16_t NAT_Insert(NAT *nat, uint32_t ip, uint16_t port);
#endif