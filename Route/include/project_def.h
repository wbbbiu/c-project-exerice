#ifndef PROKECT_DEF_H
#define PROKECT_DEF_H
#define MAX_IFACE 10
#define CACHE_MAX 1024
#define CHACE_SIZE 2011
#define BACK_LIST_MAX 1024
#define BACK_LIST_SIZE 2011
#define PENDING_MAX 32
#define NAT_MAX 8192
#define NAT_MOD 4096
#define ICMP_PORT_BEGIN 9980
#define PORT_BEGIN 10000
#define PUBLIC_NET 1
#define PRIVATE_NET 2
#define TCP 1
#define UDP 2
#define ICMP 3
#define NONE 0
#define WAN 1
#define LAN 2
#define LAN_PRIVATE 3
#include "Error.h"
#include <stddef.h>
#define BACKLIST_PATH "./Config/BackList.txt"
#define CACHE_PATH "./Config/Cache.txt"
#define EMPTY 0
#define OCCUPIED 1
#define DELETE 2
typedef enum PacketType { IP, ARP_Request, ARP_Response, ERR } PacketType;
#define my_contain_of(type, member, ptr)                                                                               \
    ({                                                                                                                 \
        const typeof(((type *)0)->member) *_ptr = (ptr);                                                               \
        (type *)((char *)_ptr - offsetof(type, member));                                                               \
    })
#endif