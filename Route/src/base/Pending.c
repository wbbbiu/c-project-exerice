#include"base/Pending.h"

int Pending_Insert(Pendings *pendings,uint32_t ip,char *buf,size_t len){
    int index=pendings->pending_count;
    if(index==PENDING_MAX){
        Pending_LRU(pendings);
    }
    pendings->pending[index].ip=ip;
    memcpy(pendings->pending[index].buf,buf,len);
    pendings->pending[index].len=len;
    clock_gettime(CLOCK_MONOTONIC,&(pendings->pending[index].ts));
    pendings->pending_count++;
    return 1;
    
}
int Pending_LRU(Pendings *pendings){
    struct timespec min_ts;
    int index=0;
   for(int i=0;i<PENDING_MAX;i++){
    struct timespec ts=pendings->pending[i].ts;
      if(i==0){
        min_ts=ts;
      }
      if(ts.tv_sec<min_ts.tv_sec){
        min_ts=ts;
        index=i;
      }
      if(ts.tv_sec==min_ts.tv_sec&&ts.tv_nsec<min_ts.tv_nsec){
        min_ts=ts;
        index=i;
      }
   }
   pendings->pending[index]=pendings->pending[pendings->pending_count--];
   pendings->pending_count--;
   return 1;
}
int Pending_Init(Pendings *pendings){
  if(!pendings){
    ERROR(ERR_PTR_NULL);
    return -1;
  }
  memset(pendings,0,sizeof(Pendings));
  return 1;
}