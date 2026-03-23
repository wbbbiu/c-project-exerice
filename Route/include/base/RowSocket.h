#ifndef ROW_SOCKET_H
#define ROW_SOCKET_H
#define _GNU_SOURCE
#include"Error.h"
#include<stdio.h>
#include<sys/socket.h>
#include<arpa/inet.h>
#include<stdint.h>
#include"project_def.h"
#include<unistd.h>
#include <sys/ioctl.h> 
#include<fcntl.h>
#include<net/if.h>
#include <linux/if_packet.h> 
#include <netinet/ether.h>   
typedef struct RowSocket RowSocket;
typedef struct MacInfo MacInfo;
struct MacInfo{
    unsigned char mac[6];
    uint32_t id;
    uint32_t ip;
    uint32_t mask;
};
struct RowSocket{
    uint8_t is_shut:1;
    uint8_t iface_count:7;
    uint16_t socketfd;
    MacInfo infos[MAX_IFACE];
};
//创建这个原始套接字并初始化，获取网卡信息包括这个网卡编号，网卡地址，ip，子网掩码
RowSocket *CreateRowSocket();
int RowSocket_Init(RowSocket *soc);
//释放内存
void RowSocketClose(RowSocket **soc);
//原始套接字监听所有类型的通信
int RowRead(RowSocket *row_socket,char *buf,size_t size_);
//使用原始套接字发送
int RowSend(RowSocket *rowsocket,unsigned char *des_mac,uint32_t ip,char *data,int data_len);
int RowShow(RowSocket *soc);
#endif