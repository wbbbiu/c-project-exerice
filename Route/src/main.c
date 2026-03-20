#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include"context/Context.h"
int main() {
   RouteContext *context=CreateRouteContext();
   while(1){
      char buf[1600];
      int recv_len;
      while((recv_len=RowRead(&context->rowsoc,buf,sizeof(buf)))>0){
         PacketType type=Row_Type_Judeg(&context->rowsoc,buf);
         if(type==ARP_Request){
            printf("Arp请求\n");
            Arp_Request_Deal(&context->rowsoc,&context->hash,buf);
         }else if(type==ARP_Response){
            printf("Arp响应\n");
            int ret=Arp_Response_Deal(&context->rowsoc,&context->hash,buf);
            if(ret==0){
               ERROR(ERR_OPT,"响应解析失败");
            }else if(ret!=1){
               Pendings *pendings=&context->pendings;
               for(int i=0;i<pendings->pending_count;i++){
                  if(ret==pendings->pending[i].ip){
                     Transmit(&context->rowsoc,&context->hash,pendings->pending[i].buf,pendings->pending[i].len);
                     pendings->pending[i]=pendings->pending[pendings->pending_count-1];
                     pendings->pending_count--;
                     break;
                  }
               }
            }
         }else if(type==IP){
            int ret=Transmit_Judge(&context->hash,buf,recv_len);
           if(ret==0){
            printf("转发失败,数据包存在问题");
           }else if(ret==1){
            printf("直接转发\n");
            Transmit(&context->rowsoc,&context->hash,buf,recv_len);
           }else{
            printf("发送请求Arp\n");
            Pending_Insert(&context->pendings,ret,buf,recv_len);
            Arp_Request_Send(&context->rowsoc,ret);
           }
         }else{
            continue;
         }
      }
   }
   CloseRouteContext(&context);
    return 0;
}