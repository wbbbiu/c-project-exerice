#include"modules/ArpDeal.h"
#include<netinet/if_ether.h>
#include"DebugTool.h"

//处理这个Arp请求报文负责回复,并记录
void Arp_Request_Deal(RowSocket *row,ArpHash *hash,char *data){
    unsigned char mac[6];
    //记录发送方信息
    unsigned char *src_mac=(unsigned char*)&data[22];
    memcpy(mac,src_mac,sizeof(unsigned char)*6);//记录这个原mac
    uint32_t src_ip=ntohl(*((uint32_t*)&data[28]));//原ip
    hash->opt.Insert(hash,src_ip,src_mac);//记录

    //找寻网卡信息
    uint32_t des_ip;
    memcpy(&des_ip,data+38,4);
    des_ip=ntohl(des_ip);
    int des_indx=-1;
    for(int i=0;i<row->iface_count;i++){
        if(des_ip==row->infos[i].ip){
            des_indx=i;
            break;
        }
    }
    if(des_indx==-1){
        printf("arp请求中该ip:%u不属于本路由器\n",des_ip);
        return ;
    }
    unsigned char des_mac[6];
    memcpy(des_mac,row->infos[des_indx].mac,sizeof(uint8_t)*6);
    /*目前拥有网卡下标des_index，
    发送方信息：src_ip src_mac
    接收方信息：des_ip,des_mac
    组包arp响应
    */
   char buf[1600];
   //以太网首部目的mac，原mac，协议类型
    struct ethhdr *mac_header=(struct ethhdr*)buf;
    memcpy(mac_header->h_source,des_mac,sizeof(uint8_t)*6);
    memcpy(mac_header->h_dest,src_mac,sizeof(uint8_t)*6);
    mac_header->h_proto=htons(ETH_P_ARP);

    //组装arp包
    /*
    硬件类型|协议类型|硬件地址长度|协议长度|请求类型
    */
    struct arphdr *arp_header=(struct arphdr*)(buf+14);
    arp_header->ar_hrd=htons(1);
    arp_header->ar_pro=htons(ETH_P_IP);
    arp_header->ar_hln=6;
    arp_header->ar_pln=4;
    arp_header->ar_op=htons(2);
    
    //组装发送信息22原mac28原ip32目的mac38目的ip
    unsigned char *send_mac=(unsigned char *)(buf+22);
    memcpy(send_mac,des_mac,sizeof(uint8_t)*6);
    uint32_t send_ip=htonl(des_ip);
    memcpy(buf+28,&send_ip,4);
    unsigned char *recv_mac=(unsigned char *)(buf+32);
    memcpy(recv_mac,src_mac,sizeof(uint8_t)*6);
    uint32_t recv_ip=htonl(src_ip);
    memcpy(buf+38,&recv_ip,4);
    int send_len=RowSend(row,src_mac,des_indx,buf,42);
    if(send_len!=42){
        ERROR(ERR_OPT,"发送出现问题");
        return ;
    }
}
//处理这个Arp响应报文记录并记录，如果解析有误会重新发送
uint32_t Arp_Response_Deal(RowSocket *row,ArpHash *hash,char *data){
      uint32_t des_ip;
      memcpy(&des_ip,data+38,4);
      des_ip=ntohl(des_ip);
      Pri_ip(des_ip);
      int des_index=-1;
      //确认接受方是否是路由器
      for(int i=0;i<row->iface_count;i++){
        if(row->infos[i].ip==des_ip){
           des_index=i;
           break;
        }
      }
      if(des_index==-1){
        return 0;
      }
      unsigned char *mac=(unsigned char *)(data+22);
      uint32_t ip=ntohl(*((uint32_t*)(data+28)));
      //记录
      uint32_t ret=hash->opt.Insert(hash,ip,mac);
      if(ret<0){
        ERROR(ERR_OPT,"arpc缓存插入失败");
      }
        return ret;
}

//发送请求这个某个ip的Arp请求报文
void Arp_Request_Send(RowSocket *row,uint32_t ip){
     char buf[1600];
     memset(buf,0,sizeof(buf));
     
     int des_index=-1;
     //找到对应在同一子网的网卡下标
     Pri_ip(ip);
     printf("网卡数目:%d \n",row->iface_count);
    for(int i=0;i<row->iface_count;i++){
        if((ip&row->infos[i].mask)==(row->infos[i].ip&row->infos[i].mask)){
                des_index=i;
                break;
        }
    }
    if(des_index==-1){
       return ;
    }
    //以太网头部构建
    struct ethhdr *header=(struct ethhdr*)buf;
    memcpy(header->h_source,row->infos[des_index].mac,sizeof(uint8_t)*6);
    unsigned char temp[6]={0xff,0xff,0xff,0xff,0xff,0xff};//目的是广播mac
    memcpy(header->h_dest,temp,sizeof(uint8_t)*6);
    header->h_proto=htons(ETH_P_ARP);

    //arp头构建
    struct arphdr *arp_header=(struct arphdr *)(buf+14);
    arp_header->ar_hrd=htons(1);
    arp_header->ar_pro=htons(ETH_P_IP);
    arp_header->ar_hln=6;
    arp_header->ar_pln=4;
    arp_header->ar_op=htons(1);
    //数据构建
    
    unsigned char *src_mac=(unsigned char *)buf+22;
    memcpy(src_mac,row->infos[des_index].mac,sizeof(uint8_t)*6);//原mac地址
    uint32_t src_ip=htonl(row->infos[des_index].ip);//原ip
    memcpy(buf+28,&src_ip,4);
    uint32_t des_ip=htonl(ip);
    memcpy(buf+38,&des_ip,4);
   
    int send_len=RowSend(row,temp,des_index,buf,42);
    if(send_len!=42){
        ERROR(ERR_OPT,"发送出现问题");
        return ;
    }else{
        printf("arp请求发送成功\n");
    }
}