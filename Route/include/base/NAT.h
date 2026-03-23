#ifndef NAT_H
#define NAT_H
#include<stdio.h>
#include<arpa/inet.h>
#include<stdint.h>
#include"project_def.h"
typedef struct  NATEntry{
   uint16_t Wan_;
   int next;
   int pre;
   int wan_next;
   int wan_pre;
   int lan_pre;
   int lan_next;
   uint64_t Lan_;
   
}NATEntry;
typedef int LANHash;
typedef int WANHash;
typedef struct NAT{
    int used_c;
    NATEntry entrys[NAT_MAX];
    WANHash wanhash[NAT_MOD];
    LANHash lanhash[NAT_MOD];
    int freelist;
    int buyslist;
    int tail;
}NAT;
void NAT_init(NAT *nat);
int WAN_query(NAT *nat,uint16_t key);
int LAN_query(NAT *nat,uint64_t key);
int NAT_insert(NAT *nat,uint32_t ip,uint16_t port);
#endif