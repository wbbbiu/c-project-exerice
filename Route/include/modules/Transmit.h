#ifndef TRANSMIT_H
#define TRANSMIT_H
#include"base/RowSocket.h"
#include"base/MacHash.h"
#include<netinet/ip.h>
int Transmit(RowSocket *row,ArpHash *hash,char *data,size_t send_len);
uint32_t Transmit_Judge(ArpHash *hash,char *data,size_t send_len);
#endif