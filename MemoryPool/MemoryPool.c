#include"MemoryPool.h"

//获取一个对象的内存
void* MemoryPool_alloc(MemoryPool*pool);
//获取释放一个对象的内存，传入对象指针
int MemoryPool_free(MemoryPool*pool,void* obj);
//销毁内存池
void MemoryPool_destory(MemoryPool**pool);

//链表添加,传入添加节点
 static inline void TempList_push(TempListNode**list,TempListNode *node);
//链表弹出头结点
static inline TempListNode* TempList_pop(TempListNode**list);
//缩小内存池
int MemoryPool_lesse(MemoryPool*pool);

//数据链创建
  MemoryChunk *chunk_create(MemoryPool *pool);
//数据链是否存在越界的检查
static inline int chunk_check(MemoryChunk *chunk,const MemoryPool*pool);
//访问队首
static inline MemoryChunk* chunk_top(MemoryChunk *chunk_list);
//弹出队首
static inline MemoryChunk *chunk_pop(MemoryChunk **chunk_list);
int inline chunk_push(MemoryChunk **chunk_list,MemoryChunk *chunk);
void inline chunk_erase(MemoryChunk **chunk_list,MemoryChunk *chunk);
static inline void chunk_model_check(MemoryChunk *chunk,MemoryPool *pool);
//观察者模式
int observer_init(Observer*observer,const MemoryPool *pool);
void observer(const MemoryPool *pool);
int pool_check(const MemoryPool*pool);
static inline void pool_enter_critical(){
  #if MEMPOOL_ISR_SAFE
  MEMPOOL_ENTER_CRITICAL();
  #endif
}
static inline void pool_exit_critical(){
  #if MEMPOOL_ISR_SAFE
  MEMPOOL_EXIT_CRITICAL();
  #endif
}
static MemoryPoolOpt opt={
    .alloc=MemoryPool_alloc,
    .destory=MemoryPool_destory,
    .free=MemoryPool_free,
    .observer=observer,
    .check=pool_check
};
//实现部分
//创建内存池
MemoryPool* create_MemoryPool(size_t block_size,size_t count){
  if(!block_size){
    ERROR(ERR_ARGS,"block不能为0");
    return NULL;
  }
  if(count<2){
    ERROR(ERR_ARGS,"count小于2没有意义");
    return NULL;
  }
  //创建内存池
      MemoryPool *pool=malloc(sizeof(MemoryPool));
      if(!pool){
        ERROR(ERR_PTR_NULL);
        return NULL;
      }
      //初始化各种信息
      pool->block_num=count;
      pool->block_size=block_size;
      pool->parttical_chunk=NULL;
      pool->free_chunk=NULL;
      pool->buys_chunk=NULL;
      pool->opt=opt;
      pool->chunk_num=0;
      pool->chunk_idle=0;
      #if OBSERVER_MODE
      if(observer_init(&pool->observer,pool)==0){
        ERROR(ERR_OPT);
        return NULL;
      }
      #endif
      //创建一个数据链并加入
      MemoryChunk *ret=chunk_create(pool);
      //操作失败
      if(ret==NULL)
      {
        free(pool);
        ERROR(ERR_PTR_NULL);
        return NULL;
      }
      return pool;
}
//获取一个对象的内存
void* MemoryPool_alloc(MemoryPool*pool){
    if(!pool){
        ERROR(ERR_PTR_NULL);
        return NULL;
      }
      TempListNode*node=NULL;
      pool_enter_critical();
      MemoryChunk *chunk=chunk_top(pool->parttical_chunk);//先从部分空闲拿取
      if(!chunk){
        chunk=chunk_top(pool->free_chunk);//否则从这个全空空闲中拿取
      }
      if(chunk){//有数据链就取出
        node=TempList_pop(&chunk->freelist);
        #if MEMPOOL_CHECK_FREE
        node->state=0;
        #endif
        if(node) chunk->free_count--;
        chunk_model_check(chunk,pool);
      }
        //修改空闲数，以及这个allo数
        #if OBSERVER_MODE 
        pool->observer.alloc_count++;
        pool->observer.free_block_count--;
        #endif
      pool_exit_critical();
      if(!node){//取法取出需要拓展
        chunk=chunk_create(pool);
        pool_enter_critical();
        node=TempList_pop(&chunk->freelist);
        #if MEMPOOL_CHECK_FREE
        node->state=0;
        #endif
        if(node) chunk->free_count--;
        chunk_model_check(chunk,pool);
        pool_exit_critical();
      }
    
     return (void*)((char*)node+sizeof(TempListNode));
}
//获取释放一个对象的内存，传入对象指针
int MemoryPool_free(MemoryPool*pool,void* obj){
      if(!pool||!obj){
        ERROR(ERR_PTR_NULL);
        return 0;
      }
      //拿到空闲节点
      TempListNode* node=(TempListNode*)((char*)obj-sizeof(TempListNode));
      //推算出所属chunk
      MemoryChunk *chunk=node->owern;
      size_t canary_size=0;
      #if MEMPOOL_CANARY
      canary_size=sizeof(uint32_t);
      #endif
      //每一个数据块的长度等于这个node+block_size+canary_size
      size_t total_size=(sizeof(TempListNode)+pool->block_size+canary_size);
      if((uintptr_t)chunk->space>(uintptr_t)obj||(uintptr_t)obj>=(uintptr_t)chunk->space+total_size*pool->block_num){
        ERROR(ERR_OPT,"当前指针是野指针");
          return 0;
      }
      if(((char*)obj-(char*)chunk->space)%total_size!=sizeof(TempListNode)){
          ERROR(ERR_OPT,"当前指针是野指针");
          return 0;
      }
      pool_enter_critical();//11111111111111
      #if MEMPOOL_CHECK_FREE
      if(node->state){
        perror("存在地址被多次释放");
        pool_exit_critical();//000000000
        return 0;
      }
      node->state=1;
      #endif
      //状态返回
      node->magic=MAGIC;
      uint32_t *canary=(uint32_t*)((char*)obj+pool->block_size);
      *canary=CANARY;
      //所属者空闲+1
      chunk->free_count++;
      //放回
      chunk_model_check(chunk,pool);//重新检查状态
      TempList_push(&chunk->freelist,node);//放回到chunk的空闲
      #if OBSERVER_MODE
      pool->observer.free_count++;
      pool->observer.free_block_count++;
      #endif
      pool_exit_critical();//000000000000000000
       MemoryPool_lesse(pool);
      //free数以及这个空闲块个数
      
      return 1;
}
//销毁内存池
void MemoryPool_destory(MemoryPool**pool){
    if(!pool||!(*pool)){
        return ;
    }
// 销毁前打印数据
    if((*pool)->chunk_num!=(*pool)->chunk_idle&&(*pool)->observer.block_current_count!=(*pool)->observer.free_block_count){
      ERROR(ERR_OPT,"当前内存池有未归还资源");
      return ;
    }
     pool_check((const MemoryPool*)(*pool));
    while((*pool)->free_chunk){
      MemoryChunk *chunk=chunk_pop(&(*pool)->free_chunk);
     free(chunk);
     chunk=NULL;
    }
    while((*pool)->buys_chunk){
      MemoryChunk *chunk=chunk_pop(&(*pool)->buys_chunk);
     free(chunk);
     chunk=NULL;
    }
    while((*pool)->parttical_chunk){
      MemoryChunk *chunk=chunk_pop(&(*pool)->parttical_chunk);
     free(chunk);
     chunk=NULL;
    }
    free(*pool);
    *pool=NULL;
    
}

//链表添加,传入添加节点
void TempList_push(TempListNode**list,TempListNode *node){
  if(!node||!list){
    ERROR(ERR_PTR_NULL);
    return ;
  }
    node->next=(*list);
    (*list)=node;
}
//链表删除
TempListNode* TempList_pop(TempListNode**list){
    if(!list){
       ERROR(ERR_EMPTY);
       return NULL;
    }
    TempListNode *obj=(*list);
    if(obj)(*list)=obj->next;
    else (*list)=NULL;
    obj->next=NULL;
    return obj;
}
//缩小内存池
int MemoryPool_lesse(MemoryPool*pool){
    //此时删除一个
    pool_enter_critical();
    if(pool->chunk_idle>1){
      MemoryChunk *delete_chunk=chunk_pop(&pool->free_chunk);
      if(delete_chunk){
        pool->chunk_num--;
        pool->chunk_idle--;
      }
      #if OBSERVER_MODE
      pool->observer.chunk_current_count--;
      pool->observer.block_current_count-=pool->block_num;
      pool->observer.free_block_count-=pool->block_num;
      #endif
      pool_exit_critical();
      free(delete_chunk);
      delete_chunk=NULL;
    }else{
      pool_exit_critical();
    }
    
      return 1;
}
MemoryChunk *chunk_create(MemoryPool *pool){
  if(!pool){
    ERROR(ERR_PTR_NULL);
    return NULL;
   }
    size_t canary_size=0;
    #if MEMPOOL_CANARY
    canary_size=sizeof(uint32_t);
    #endif
    //创建数据链包含数据链本身，然后还包含block_num个包含节点，数据以及这个canary的内存块
    size_t total_size=sizeof(MemoryChunk)+(sizeof(TempListNode)+pool->block_size+canary_size)*pool->block_num;
    MemoryChunk *chunk=(MemoryChunk*)malloc(total_size);
    if(!chunk){
      ERROR(ERR_MEM);
      return NULL;
    }
    //每个节点的跳跃就是节点+数据+canary
    size_t junp=sizeof(TempListNode)+pool->block_size+canary_size;
    //每个节点需要设置这个magic和这个canary
    for(int i=0;i<pool->block_num;i++){
      //第一个就是从space开始然后每次跳跃i个跳跃点
      TempListNode *node=(TempListNode*)((char*)chunk->space+i*junp);

      pool_enter_critical();//11111111111111
     
      node->owern=chunk;
      //设置这个magic
      #if MEMPOOL_MAGIC
      node->magic=MAGIC;
      #endif
      //设置这个canary,地址因该是node和这个block之后
      #if MEMPOOL_CANARY
      uint32_t *canary=(uint32_t*)((char*)node+sizeof(TempListNode)+pool->block_size);
      *canary=CANARY;
      #endif
      TempList_push(&chunk->freelist,node);
      pool_exit_critical();//000000000000000000
   
    }
    
    pool_enter_critical();//11111111111111
    chunk->free_count=pool->block_num;
    pool->chunk_num++;
    chunk->state=CHUNK_STATE_PARTIAL;
    chunk_push(&pool->parttical_chunk,chunk);
    #if OBSERVER_MODE
    pool->observer.chunk_current_count++;
    pool->observer.chunk_peak_count=MAX(pool->observer.chunk_peak_count,pool->observer.chunk_current_count);
    pool->observer.block_current_count+=pool->block_num;
    pool->observer.free_block_count+=pool->block_num;
    pool->observer.block_peak_count=MAX(pool->observer.block_current_count,pool->observer.block_peak_count);
    #endif
    pool_exit_critical();//000000000000000000
    return chunk;
}

int chunk_check(MemoryChunk *chunk,const MemoryPool *pool){
  if(!chunk){
    ERROR(ERR_PTR_NULL);
    return 0;
  }
    //计算canary
    size_t canary_size=0;
    #if MEMPOOL_CANARY
    canary_size=sizeof(uint32_t);
    #endif
    //每个节点的跳跃就是节点+数据+canary
    size_t junp=sizeof(TempListNode)+pool->block_size+canary_size;
    //每个节点需要设置这个magic和这个canary
    for(int i=0;i<pool->block_num;i++){
      //第一个就是从space开始然后每次跳跃i个跳跃点
      TempListNode *node=(TempListNode*)((char*)chunk->space+i*junp);
      //设置这个magic
      pool_enter_critical();//11111111111111
      #if MEMPOOL_MAGIC
      if(node->magic!=MAGIC){
        ERROR(ERR_OPT,"向前遍历越界");
        pool_exit_critical();//00000000000
        return 0;
      }
      #endif
      //设置这个canary,地址因该是node和这个block之后
      #if MEMPOOL_CANARY
      uint32_t *canary=(uint32_t*)((char*)node+sizeof(TempListNode)+pool->block_size);
      if(*canary!=CANARY){
        ERROR(ERR_OPT,"向后遍历越界");
        pool_exit_critical();//00000000000
        return 0;
      }
      pool_exit_critical();//00000000000
      #endif
    }
    return 1;
}
int observer_init(Observer*observer,const MemoryPool*pool){
  if(!observer||!pool){
    ERROR(ERR_PTR_NULL);
    return 0;
  }
  memset(observer,0,sizeof(Observer));
  return 1;
}
void observer(const MemoryPool *pool){
  if(!pool){
    ERROR(ERR_PTR_NULL);
    return ;
  }
  const Observer obs=pool->observer;
  printf("内存池信息\n");
  printf("内存池alloc次数%ld\n",obs.alloc_count);
  printf("内存池free次数%ld\n",obs.free_count);
  printf("内存池当前数据链数%ld\n",obs.chunk_current_count);
  printf("内存池当前数据链峰值数%ld\n",obs.chunk_peak_count);
  printf("内存池当前内存池块数%ld\n",obs.block_current_count);
  printf("内存池当前内存块峰值数%ld\n",obs.block_peak_count);
  printf("内存池当前空闲内存块数%ld\n",obs.free_block_count);
}

int pool_check(const MemoryPool*pool){
  //检查是否被破坏
  #if MEMPOOL_CANARY||MEMPOOL_MAGIC
  MemoryChunk *chunk =pool->free_chunk;
  while(chunk){
    int ret=chunk_check(chunk,pool);
    if(ret==0) return ret;
    chunk=chunk->next;
  }
  chunk =pool->buys_chunk;
  while(chunk){
    int ret=chunk_check(chunk,pool);
    if(ret==0) return ret;
    chunk=chunk->next;
  }
  chunk =pool->parttical_chunk;
  while(chunk){
    int ret=chunk_check(chunk,pool);
    if(ret==0) return ret;
    chunk=chunk->next;
  }
  return 1;
  #endif
}
MemoryChunk* chunk_top(MemoryChunk *chunk_list){
  MemoryChunk *chunk=chunk_list;
  return chunk;
}
//弹出队首
MemoryChunk *chunk_pop(MemoryChunk **chunk_list){
  if(!chunk_list){
    ERROR(ERR_PTR_NULL);
    return NULL;
  }
  MemoryChunk *chunk=(*chunk_list);
  if(chunk)(*chunk_list)=chunk->next;
  else (*chunk_list)=NULL;
  if(chunk->next) chunk->next->pre=NULL;
  return chunk;
}
int chunk_push(MemoryChunk **chunk_list,MemoryChunk *chunk){
   if(!chunk_list||!chunk){
    ERROR(ERR_PTR_NULL);
    return 0;
   }
   if(*chunk_list) (*chunk_list)->pre=chunk;
   chunk->next=(*chunk_list);
   (*chunk_list)=chunk;
   return 1;
}
void chunk_model_check(MemoryChunk *chunk,MemoryPool *pool){

  Chunk_State old_state,new_state;
  old_state=chunk->state;
  new_state=old_state;
  if(chunk->free_count==pool->block_num-1){
      new_state=CHUNK_STATE_PARTIAL;
  }
  else if(chunk->free_count==0){
    new_state=CHUNK_STATE_FULL;
  }
  else if(chunk->free_count==pool->block_num){
    new_state=CHUNK_STATE_EMPTY;
  }
  chunk->state=new_state;
  if(old_state==new_state){
   
    return ;
  }
  // 先根据old_state从旧链表摘除
switch(old_state){
  case CHUNK_STATE_EMPTY:
      chunk_erase(&pool->free_chunk, chunk);
      pool->chunk_idle--;
      break;
  case CHUNK_STATE_PARTIAL:
      chunk_erase(&pool->parttical_chunk, chunk);
      break;
  case CHUNK_STATE_FULL:
      chunk_erase(&pool->buys_chunk, chunk);
      break;
}

// 再根据new_state加入新链表
switch(new_state){
  case CHUNK_STATE_EMPTY:
      chunk_push(&pool->free_chunk, chunk);
      pool->chunk_idle++;
      break;
  case CHUNK_STATE_PARTIAL:
      chunk_push(&pool->parttical_chunk, chunk);
      break;
  case CHUNK_STATE_FULL:
      chunk_push(&pool->buys_chunk, chunk);
      break;
}
 
}
void chunk_erase(MemoryChunk **chunk_list,MemoryChunk *chunk){
  if(!chunk_list)
  {
    ERROR(ERR_PTR_NULL);
    return ;
  }
  if(!chunk){
   return;
  }
  if((*chunk_list)==chunk){
    (*chunk_list)=chunk->next;
    if((*chunk_list)) (*chunk_list)->pre=NULL;
  }else{
    if(chunk->next)
  chunk->next->pre=chunk->pre;
  if(chunk->pre)
  chunk->pre->next=chunk->next;
  }
}
