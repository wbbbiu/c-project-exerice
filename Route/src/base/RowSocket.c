#include"base/RowSocket.h"
//初始化获取这个网卡信息
int RowShow(RowSocket *soc){
    if(!soc){
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    for (int i = 0; i < soc->iface_count; i++)
    {
        char buf[20];
        printf("IP: %s\n", inet_ntop(AF_INET,&soc->infos[i].ip,buf,sizeof(buf)));
        printf("Netmask: %s\n", inet_ntop(AF_INET,&soc->infos[i].mask,buf,sizeof(buf)));
        printf("Index: %d\n", soc->infos[i].id);
        printf("MAC: %02x:%02x:%02x:%02x:%02x:%02x\n\n",
            soc->infos[i].mac[0],
            soc->infos[i].mac[1],
            soc->infos[i].mac[2],
            soc->infos[i].mac[3],
            soc->infos[i].mac[4],
            soc->infos[i].mac[5]);
    }
    return 1;
    
}
 static int NetWork_Card_Init(RowSocket *row){
    //1.创建一个套接字
    int socketfd=socket(AF_INET,SOCK_STREAM,0);
    if(socketfd<0){
        ERROR(ERR_OPT,"RowSocket初始化失败");
       return -1;
    }
    struct ifreq reqs[MAX_IFACE];//存储网卡信息的数组
    struct ifconf conf;//我们可以获取网卡信息但是不知道有多少个
    conf.ifc_len=sizeof(reqs);
    conf.ifc_buf=(caddr_t)reqs;
    ioctl(socketfd,SIOCGIFCONF,&conf);//获取所有网卡名
    row->iface_count=conf.ifc_len/sizeof(struct ifreq);//获取到的长度/网卡信息大小知道有多少个网卡
    for(int i=0;i<row->iface_count;i++){//每个网卡我们在依次获得详细信息
        if(ioctl(socketfd,SIOCGIFADDR,&reqs[i])==0){//获取网卡tp地址
            struct sockaddr_in* ip = (struct sockaddr_in*)&reqs[i].ifr_addr;
        printf("IP: %s\n", inet_ntoa(ip->sin_addr));
        row->infos[i].ip=ntohl(ip->sin_addr.s_addr);
        }else{
            ERROR(ERR_OPT,"ip获取失败");
            close(socketfd);
            return -1;
        }
        if(ioctl(socketfd,SIOCGIFNETMASK,&reqs[i])==0){//子网掩码
            struct sockaddr_in* mask = (struct sockaddr_in*)&reqs[i].ifr_netmask;
            printf("Netmask: %s\n", inet_ntoa(mask->sin_addr));
            
            row->infos[i].mask=ntohl(mask->sin_addr.s_addr);
        }else{
            ERROR(ERR_OPT,"子网掩码获取失败");
            close(socketfd);
            return -1;
        }
        if(ioctl(socketfd,SIOCGIFINDEX,&reqs[i])==0){//网卡编号
            row->infos[i].id=reqs[i].ifr_ifindex;//id
            printf("Index: %d\n", reqs[i].ifr_ifindex);
        }else{
            ERROR(ERR_OPT,"网卡索引获取失败");
            close(socketfd);
            return -1;
        }
        if(ioctl(socketfd,SIOCGIFHWADDR,&reqs[i])==0){//网卡mac地址
            memcpy(row->infos[i].mac,reqs[i].ifr_hwaddr.sa_data, 6);
            printf("MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
                row->infos[i].mac[0],
                row->infos[i].mac[1],
                row->infos[i].mac[2],
                row->infos[i].mac[3],
                row->infos[i].mac[4],
                row->infos[i].mac[5]);
        }else{
            ERROR(ERR_OPT,"网卡索引获取失败");
            close(socketfd);
            return -1;
        }
    }
    close(socketfd);
    return 0;
}
static inline void  set_nonblocking(int fd){
     int flags=fcntl(fd,F_GETFL,0);
     if(fcntl(fd,F_SETFL,flags|O_NONBLOCK)==-1){
        perror("fcntl F_SETFL");
        return ;
     }
}
RowSocket *CreateRowSocket(){
     RowSocket *soc=(RowSocket*)malloc(sizeof(RowSocket));
     if(!soc){
        ERROR(ERR_MEM);
        return 0;
     }
     memset(soc,0,sizeof(RowSocket));
     soc->iface_count=0;
     soc->is_shut=0;
     NetWork_Card_Init(soc);//获取网卡信息
     //创建原始套接字
     soc->socketfd=socket(AF_PACKET,SOCK_RAW,htons(ETH_P_ALL));
     if(soc<0){
        free(soc);
        soc=NULL;
        return NULL;
     }
     set_nonblocking(soc->socketfd);
     return soc;
}
int RowSocket_Init(RowSocket *soc){
    if(!soc){
        ERROR(ERR_PTR_NULL);
        return 0;
     }
     memset(soc,0,sizeof(RowSocket));
     soc->iface_count=0;
     soc->is_shut=0;
     NetWork_Card_Init(soc);//获取网卡信息
     //创建原始套接字
     soc->socketfd=socket(AF_PACKET,SOCK_RAW,htons(ETH_P_ALL));
     if(soc->socketfd<0){
        ERROR(ERR_OPT);
        return 0;
     }
     set_nonblocking(soc->socketfd);
     return 1;
     
}
int RowRead(RowSocket *row_socket,char *buf,size_t size_){
    int w=recvfrom(row_socket->socketfd,buf,size_,0,NULL,NULL);
    if(w<0){
        return w;
    }
    return w;
}
//原始套接字，网卡下标，数据，数据长度
int RowSend(RowSocket *rowsocket,unsigned char *des_mac,uint32_t index,char *data,int data_len){
      struct sockaddr_ll send_addr;
      send_addr.sll_family=AF_PACKET;
      send_addr.sll_ifindex=rowsocket->infos[index].id;
      send_addr.sll_protocol=htons(ETH_P_IP);
      send_addr.sll_hatype = 0;                   // 硬件类型
      send_addr.sll_pkttype = 0;                  // 包类型（发送时忽略）
      send_addr.sll_halen = ETH_ALEN;             // MAC 地址长度 = 6
      memcpy(send_addr.sll_addr,des_mac,ETH_ALEN);
      int send_len=sendto(rowsocket->socketfd,data,data_len,0,(struct sockaddr*)&send_addr,sizeof(send_addr));
      return send_len;
}
void RowSocketClose(RowSocket **soc){
    if(!soc){
        ERROR(ERR_PTR_NULL);
        return ;
    }
    free(*soc);
}
