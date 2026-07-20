#include"DebugTool.h"
void Pri_ip(uint32_t ip){
    uint8_t p1 = (ip >> 24) & 0xFF;
    uint8_t p2 = (ip >> 16) & 0xFF;
    uint8_t p3 = (ip >> 8)  & 0xFF;
    uint8_t p4 = ip & 0xFF;
    printf( "ip=%u.%u.%u.%u\n", p1, p2, p3, p4);
  }
  void Pri_mac(unsigned char *mac){
    printf("MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
        mac[0],
        mac[1],
        mac[2],
        mac[3],
        mac[4],
        mac[5]);
  }