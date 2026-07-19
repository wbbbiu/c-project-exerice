#ifndef ROUTE_H
#define ROUTE_H
#define _GNU_SOURCE
#include "Error.h"
#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdint.h>
#include "project_def.h"
#include <unistd.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <net/if.h>
#include <linux/if_packet.h>
#include <netinet/ether.h>
#include <sys/epoll.h>
#include <string.h>

typedef struct Route Route;
typedef struct MacInfo MacInfo;

// 网卡基本信息
struct MacInfo {
    unsigned char mac[6]; // 网卡地址
    uint32_t id;          // 网卡编号
    uint32_t ip;          // 网卡ip地址
    uint32_t mask;        // 网卡子网掩码
    int fd;               // 该网卡的原始套接字
};

// 路由信息（一张网卡一个套接字，epoll监听）
struct Route {
    uint8_t is_shut : 1;
    uint8_t iface_count : 7;  // 网卡数量
    MacInfo infos[MAX_IFACE]; // 网卡基本信息
    int epoll_fd;             // epoll实例描述符
    int wan_index;            // WAN网卡的sll_ifindex
    int wan_i;                // WAN网卡在infos中的下标
};

// 创建这个路由实例,并且进行这个初始化包含这个获取网卡信息以及配置epoll监听描述符
Route *Route_Create(char *network);
// 原地初始化路由
int Route_Init(Route *route, char *network);
// 释放内存，关闭所有套接字
void Route_Close(Route **route);
// epoll阻塞读取数据
int Route_Read(Route *route, unsigned char *buf, size_t size_, MacInfo **macinfo);
// 发送IP包
int Route_SendIPMsg(Route *route, unsigned char *des_mac, MacInfo *macinfo, unsigned char *data, int data_len);
// 发送ARP包
int Route_SendARPMsg(Route *route, unsigned char *des_mac, MacInfo *macinfo, unsigned char *data, int data_len);
// 展示网卡信息
int Route_Show(Route *route);
#endif
