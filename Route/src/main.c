#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include<pthread.h>
#include"context/Context.h"
void *task(void *ptr){
   RouteContext *context=(RouteContext*)ptr;
   Start_Cmd(&context->list,&context->rowsoc);
   return NULL;
}
int main() {
   RouteContext *context=CreateRouteContext();
   pthread_t pfd;
   pthread_create(&pfd,NULL,task,(void*)context);
   while(1){
      char buf[1600];
      int recv_len;
      while((recv_len=RowRead(&context->rowsoc,buf,sizeof(buf)))>0){
         PacketType type=Row_Type_Judeg(&context->rowsoc,&context->list,buf);
         if(type==ARP_Request){
            #if TEST_DEBUG
            printf("Arp请求\n");
           #endif
            Arp_Request_Deal(&context->rowsoc,&context->hash,buf);
         }else if(type==ARP_Response){
            #if TEST_DEBUG
            printf("Arp响应\n");
            #endif
            int ret=Arp_Response_Deal(&context->rowsoc,&context->hash,buf);
            if(ret==0){
              ;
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
            #if TEST_DEBUG
            printf("转发失败,数据包存在问题");
            #endif
           }else if(ret==1){
            #if TEST_DEBUG
            printf("直接转发\n");
            #endif
            Transmit(&context->rowsoc,&context->hash,buf,recv_len);
           }else{
            #if TEST_DEBUG
            printf("发送请求Arp\n");
            #endif
            Pending_Insert(&context->pendings,ret,buf,recv_len);
            Arp_Request_Send(&context->rowsoc,ret);
           }
         }else{
            continue;
         }
      }
   }
   CloseRouteContext(&context);
   pthread_join(pfd,NULL);
    return 0;
}