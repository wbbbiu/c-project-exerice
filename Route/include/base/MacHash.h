#ifndef MAC_HASH_H
#define MAC_HASH_H
#include<stdint.h>
#include<stddef.h>
#include<arpa/inet.h>
#include<string.h>
#include"project_def.h"
typedef struct ArpHash ArpHash;
typedef struct ArpEntry ArpEntry;
typedef struct ArpHashOpt ArpHashOpt;
struct ArpEntry{
    uint8_t state;
    uint32_t ip;
    unsigned char mac[6];
    ArpEntry *lru_pre;
    ArpEntry *lru_next;
};
struct ArpHashOpt
{
   unsigned char * (*Query)(ArpHash *arphash,uint32_t ip);
    uint32_t (*Insert)(ArpHash *arphash,uint32_t ip,unsigned char *mac);
};
struct ArpHash{
    uint16_t used_count;
    ArpEntry hash_table[CHACE_SIZE];
    ArpEntry *Cache_List;
    ArpEntry *tail;
    ArpHashOpt opt;
};
uint16_t ArpHash_Init(ArpHash *hash);
unsigned char * ArpHash_Query(ArpHash *arphash,uint32_t ip);
uint32_t ArpHash_Insert(ArpHash *arphash,uint32_t ip,unsigned char *mac);
int ArpHash_Load(ArpHash *hash);
int ArpHash_Store(ArpHash *hash);
#endif