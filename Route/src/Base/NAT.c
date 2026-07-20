#include "Base/NAT.h"
// 对于这个查询的时候更新这个位置，维护保证这个链表前面是最久没使用的
static void reflush(NAT *nat, int index);
// LRU思想直接将这个忙碌理解中最久的踢出并加入空闲
static int NAT_LRU(NAT *nat);
static inline int FreeListPop(NAT *nat)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    if (nat->freelist == -1) {
        ERROR(ERR_EMPTY);
        return -1;
    }
    int index = nat->freelist;
    nat->freelist = nat->entrys[index].next;
    nat->entrys[index].next = -1;
    nat->entrys[index].pre = -1;
    return index;
}
static inline void FreeListPush(NAT *nat, int index)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return;
    }
    nat->entrys[index].next = nat->freelist;
    nat->entrys[index].pre = -1;
    nat->freelist = index;
}
static inline void BusyListPush(NAT *nat, int index)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return;
    }
    if (nat->buys_tail == -1) {
        nat->buys_tail = index;
        nat->entrys[index].next = -1;
        nat->entrys[index].pre = -1;
        nat->buyslist = index;
        return;
    }
    nat->entrys[index].next = -1;
    nat->entrys[index].pre = nat->buys_tail;
    nat->entrys[nat->buys_tail].next = index;
    nat->buys_tail = index;
}
static inline int BuysListPop(NAT *nat)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    if (nat->buyslist == -1) {
        ERROR(ERR_EMPTY);
        return -1;
    }
    int index = nat->buyslist;
    nat->buyslist = nat->entrys[index].next;
    if (nat->buyslist != -1) {
        nat->entrys[nat->buyslist].pre = -1;
    }
    nat->entrys[index].next = -1;
    nat->entrys[index].pre = -1;
    return index;
}
static inline void BusyListErase(NAT *nat, int index)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return;
    }
    int pre = nat->entrys[index].pre;
    int next = nat->entrys[index].next;
    if (pre != -1) {
        nat->entrys[pre].next = next;
    } else {
        nat->buyslist = next;
    }
    if (next != -1) {
        nat->entrys[next].pre = pre;
    } else {
        nat->buys_tail = pre;
    }
    nat->entrys[index].next = -1;
    nat->entrys[index].pre = -1;
}

/*
@brief 从Lan哈希桶的链表中删除
@param nat NAT表
@param index 要删除的节点的下标
@param bucket 从那个哈希桶中删除
@return 1 成功
*/
int lanhash_bucket_remove(NAT *nat, int index, int bucket)
{
    int pre_lan = nat->entrys[index].lan_pre;
    int next_lan = nat->entrys[index].lan_next;
    if (pre_lan != -1) {
        nat->entrys[pre_lan].lan_next = next_lan;
    } else {
        nat->lanhash[bucket] = next_lan;
    }
    if (next_lan != -1) {
        nat->entrys[next_lan].lan_pre = pre_lan;
    }
    nat->entrys[index].lan_next = -1;
    nat->entrys[index].lan_pre = -1;
    return 1;
}
static inline void lanhash_bucket_insert(NAT *nat, int bucket, int index)
{
    nat->entrys[index].lan_next = nat->lanhash[bucket];
    nat->entrys[index].lan_pre = -1;
    nat->lanhash[bucket] = index;
    if (nat->entrys[index].lan_next != -1) {
        nat->entrys[nat->entrys[index].lan_next].lan_pre = index;
    }
}
static inline void reflush(NAT *nat, int index)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return;
    }
    BusyListErase(nat, index);
    BusyListPush(nat, index);
}
// 根据这个ip:port定位桶哈希
static inline int PositioningBucket(uint64_t key)
{
    uint32_t ip = key >> 16;
    uint16_t port = key & 0xFFFF;
    return ((ip) & (NAT_MOD - 1)) ^ ((ip >> 16) & (NAT_MOD - 1)) ^ ((port) & (NAT_MOD - 1));
}
int NAT_LRU(NAT *nat)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    int opt_count = NAT_MAX / 100; // 踢出百分之一81个
    for (int i = 0; i < opt_count; i++) {
        // 从忙碌中删除这个最久没使用的头
        int head = BuysListPop(nat);
        FreeListPush(nat, head);
        // 从Lan哈希桶的链表中删除
        uint64_t key_lan = nat->entrys[head].Lan_;
        int bucket = PositioningBucket(key_lan);
        lanhash_bucket_remove(nat, head, bucket);
        nat->used_c--;
    }
    return -1;
}
int NAT_Get_Port(NAT *nat)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    int ret = -1;
    ret = FreeListPop(nat);
    nat->used_c++;
    return ret;
}
void NAT_init(NAT *nat)
{
    nat->buyslist = -1;
    int port = PORT_BEGIN;
    for (int i = 0; i < NAT_MAX; i++) {
        nat->entrys[i].Wan_ = port++;
        nat->entrys[i].pre = i - 1;
        nat->entrys[i].next = i + 1 == NAT_MAX ? -1 : i + 1;
    }
    nat->freelist = 0;
    nat->buys_tail = -1;
    nat->used_c = 0;
    memset(nat->lanhash, -1, sizeof(nat->lanhash));
}
uint64_t WAN_query(NAT *nat, uint16_t key)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    int index = key - PORT_BEGIN;

    if (index < 0 || index >= NAT_MAX) {
        return 0;
    }
    reflush(nat, index);
    return nat->entrys[index].Lan_;
}
uint16_t LAN_query(NAT *nat, uint32_t ip, uint16_t port)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    uint64_t key = (uint64_t)ip << 16 | port;
    int bucket = PositioningBucket(key);
    int node = nat->lanhash[bucket];
    while (node != -1) {
        if (nat->entrys[node].Lan_ == key) {
            reflush(nat, node);
            return nat->entrys[node].Wan_;
        }
        node = nat->entrys[node].lan_next;
    }
    return NAT_Insert(nat, ip, port);
}
uint16_t NAT_Insert(NAT *nat, uint32_t ip, uint16_t port)
{
    if (!nat) {
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    // 提供ip和端口进行分配
    uint64_t key = (uint64_t)ip << 16 | port;
    // 没有端口了LRU重新获取资源
    if (nat->used_c == NAT_MAX) {
        NAT_LRU(nat);
    }
    // 有资源之后取出资源，给的是资源下标
    int index = NAT_Get_Port(nat);
    nat->entrys[index].Lan_ = key;
    BusyListPush(nat, index);
    int bucket = PositioningBucket(key);
    lanhash_bucket_insert(nat, bucket, index);
    return nat->entrys[index].Wan_;
}
