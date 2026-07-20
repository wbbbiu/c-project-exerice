#ifndef MAC_HASH_H
#define MAC_HASH_H
#include <stdint.h>
#include <stddef.h>
#include <arpa/inet.h>
#include <string.h>
#include "project_def.h"
typedef struct ArpHash ArpHash;
typedef struct ArpEntry ArpEntry;
typedef struct ArpHashOpt ArpHashOpt;
/*
 *这个地方Arp也需要反复使用查询次数较多我们也使用这个哈希表,使用这个ip作为这个key
 *然后这个ArpEntry中的state就是这个哈希表的value,分别有三种情况,同时这个ArpEntry还记录着别的我们需要的信息
 *另外这个地方因为这个arp是有限的不可能一直加入因此这个地方我们还需要一个队列,头删尾插,使用这个LRU缓存,
 *每次这个arp被查询之后会重新插入保证这个arp的更新,这个最长没使用的在前面
 */
struct ArpEntry {
    uint8_t state;
    uint32_t ip;
    unsigned char mac[6];
    ArpEntry *lru_pre;
    ArpEntry *lru_next;
};
struct ArpHashOpt {
    unsigned char *(*Query)(ArpHash *arphash, uint32_t ip);
    uint32_t (*Insert)(ArpHash *arphash, uint32_t ip, unsigned char *mac);
};
struct ArpHash {
    uint16_t used_count;
    uint16_t del_count;
    ArpEntry hash_table[CHACE_SIZE];
    ArpEntry *Busy_List;
    ArpEntry *Free_List;
    ArpEntry *tail;
    ArpHashOpt opt;
};
uint16_t ArpHash_Init(ArpHash *hash);
unsigned char *ArpHash_Query(ArpHash *arphash, uint32_t ip);
// 返回值为0代表插入失败，为1代表更新，为1以外的值是插入成功的ip
uint32_t ArpHash_Insert(ArpHash *arphash, uint32_t ip, unsigned char *mac);
int ArpHash_Load(ArpHash *hash);
int ArpHash_Store(ArpHash *hash);
#endif