#include"modules/Transmit.h"
#include"DebugTool.h"
static inline uint16_t checksum(uint16_t *buf, int len)
{
    uint32_t sum = 0;
    while (len > 0) {
        sum += *buf++;
        len -= 2;
    }
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);
    return ~sum;
}
int Transmit(RowSocket *row,ArpHash *hash,char *data,size_t send_len){
  //找出这个目的ip，寻找同一子网的网卡转发
    uint32_t des_ip;
    memcpy(&des_ip,data+30,4);
    des_ip=ntohl(des_ip);
      int des_index=-1;
      for(int i=0;i<row->iface_count;i++){
        MacInfo info=row->infos[i];
        if((des_ip&info.mask)==(info.ip&info.mask)){
            des_index=i;
            break;
        }
      }
      if(des_index==-1){
        ERROR(ERR_OPT,"无法转发路由器并未接入该网络");
        return 0;
      }
      struct iphdr ip_header;
      memcpy(&ip_header,data+14,sizeof(struct iphdr));
      ip_header.ttl--;
      ip_header.check=0;
      ip_header.check=checksum((uint16_t*)&ip_header,sizeof(struct iphdr));
      memcpy(data+14,&ip_header,sizeof(struct iphdr));
      #if TEST_DEBUG
      printf("网络使用ip:");
      Pri_ip(row->infos[des_index].ip);
      #endif
      unsigned char *des_mac=(unsigned char *)(data);
      unsigned char *src_mac=(unsigned char *)(data+6);
      memcpy(src_mac,row->infos[des_index].mac,sizeof(uint8_t)*6);
      unsigned char *temp_ptr=hash->opt.Query(hash,des_ip);
      memcpy(des_mac,temp_ptr,sizeof(uint8_t)*6);
      #if TEST_DEBUG
      printf("发送的原mac：");
      Pri_mac(src_mac);
      printf("发送的目的mac：");
      Pri_mac(des_mac);
      printf("raw: %02x %02x\n", data[12], data[13]);
      #endif
      RowSend(row,des_mac,des_index,data,send_len);
      return 1;
}
//失败返回0,有arp缓存返回1,无arp缓存返回ip
uint32_t Transmit_Judge(ArpHash *hash,char *data,size_t send_len){
  if(send_len<32){
    return 0;
  }
  uint32_t des_ip;
  memcpy(&des_ip,data+30,4);
  des_ip=ntohl(des_ip);
  unsigned char *des_mac=hash->opt.Query(hash,des_ip);
  if(des_mac){
    return 1;
  }else {
    return des_ip;
  }
}