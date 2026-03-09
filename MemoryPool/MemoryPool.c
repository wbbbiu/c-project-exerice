#include"MemoryPool.h"

//获取一个对象的内存
void* MemoryPool_alloc(MemoryPool*pool);
//获取释放一个对象的内存，传入对象指针
int MemoryPool_free(MemoryPool*pool,void* obj);
//销毁内存池
void MemoryPool_destory(MemoryPool**pool);

//链表添加,传入添加节点
void TempList_push(TempListNode**list,TempListNode *node);
//链表删除指定节点
int TempList_erase(TempListNode**list,TempListNode *node);
//链表弹出头结点
TempListNode* TempList_pop(TempListNode**list);
//
//扩大这个内存池
int MemoryPool_expansion(MemoryPool*pool);
//缩小内存池
int MemoryPool_lesse(MemoryPool*pool);

//数据链检查更新是否空闲
void chunk_add_idle(MemoryChunk*chunk,MemoryPool*pool);
//数据链检查缩小
void chunk_sub_idle(MemoryChunk*chunk,MemoryPool*pool);
//数据链创建
MemoryChunk *chunk_create(MemoryPool *pool);
//销毁数据链的时候对这个空闲链表处理
void deal_freelist(MemoryChunk *chunk,MemoryPool *pool);
//销毁数据链
int chunk_destory(MemoryChunk**chunk,MemoryPool *pool);
//数据链是否存在越界的检查
int chunk_check(MemoryChunk *chunk,const MemoryPool*pool);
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
  if(!block_size||!count){
    ERROR(ERR_ARGS,"block和count不能为0");
    return 0;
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
      pool->freelist=NULL;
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
//
//获取一个对象的内存
void* MemoryPool_alloc(MemoryPool*pool){
    if(!pool){
        ERROR(ERR_PTR_NULL);
        return NULL;
      }
      //取出空闲节点
      TempListNode*node=TempList_pop(&pool->freelist);
      //如果没有空闲开始扩充
      if(!node){
        int ret=MemoryPool_expansion(pool);
        if(!ret){
          return NULL;
        }
        node=TempList_pop(&pool->freelist);
      }
      //找到所属数据链
      MemoryChunk *chunk=node->owern;
      pool_enter_critical();//11111111111111
      //数据链空闲内存-1
      chunk->free_count--;
      #if MEMPOOL_CHECK_FREE
      node->state=0;
      #endif
      int should_sub=0;
      if(chunk->free_count==pool->block_num-1){
        pool->chunk_idle--;
        should_sub=1;
      }
      pool_exit_critical();//000000000000000000
      if(should_sub){
        TempList_erase(&pool->free_chunk,&chunk->node);
        TempList_push(&pool->buys_chunk,&chunk->node);
      }
      //修改空闲数，以及这个allo数
      #if OBSERVER_MODE 
      pool->observer.alloc_count++;
      pool->observer.free_block_count--;
      #endif
     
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
      //所属者空闲+1
      chunk->free_count++;
      //状态返回
      node->magic=MAGIC;
      uint32_t *canary=(uint32_t*)((char*)obj+pool->block_size);
      *canary=CANARY;
      int should_add=0;
      if(chunk->free_count==pool->block_num){
        pool->chunk_idle++;
        should_add=1;
      }
      //放回
      pool_exit_critical();//000000000000000000
      TempList_push(&pool->freelist,node);
     if(should_add){
      TempList_erase(&pool->buys_chunk,&chunk->node);
      TempList_push(&pool->free_chunk,&chunk->node);
      MemoryPool_lesse(pool);
     }
      //free数以及这个空闲块个数
      #if OBSERVER_MODE
      pool->observer.free_count++;
      pool->observer.free_block_count++;
      #endif
      
      return 1;
}
//销毁内存池
void MemoryPool_destory(MemoryPool**pool){
    if(!pool||!(*pool)){
        return ;
    }
   
// 销毁前打印数据
    if((*pool)->chunk_num!=(*pool)->chunk_idle){
      ERROR(ERR_OPT,"当前内存池有未归还资源");
      return ;
    }
    
     pool_check((const MemoryPool*)(*pool));
     printf("check ok\n");
    while((*pool)->free_chunk){
      TempListNode* node=TempList_pop(&(*pool)->free_chunk);
      MemoryChunk *chunk=my_container_of(MemoryChunk,node,node);
     free(chunk);
     chunk=NULL;
    }
    free(*pool);
    *pool=NULL;
    
}
int TempList_erase(TempListNode**list,TempListNode *node){
   pool_enter_critical();
  if(!list||!(*list)||!node){
    ERROR(ERR_EMPTY);
    pool_exit_critical();
    return 0;
  }
  if((*list)==node||node->pre==NULL){
    pool_exit_critical();
    TempList_pop(list);
    return 1;
  }else{
    TempListNode *pre=node->pre;
    if(node->next) node->next->pre=pre;
    if(pre->next) pre->next=node->next;
    node->next=NULL;
    node->pre=NULL;
    pool_exit_critical();
  }
  return 1;
}
//链表添加,传入添加节点
void TempList_push(TempListNode**list,TempListNode *node){
  pool_enter_critical();
  if(!node||!list){
    ERROR(ERR_PTR_NULL);
    pool_exit_critical();
    return ;
  }
  
     node->pre=NULL;
     if((*list)) (*list)->pre=node;
    node->next=(*list);
    (*list)=node;
    pool_exit_critical();//11111111111111
  
  
}
//链表删除
TempListNode* TempList_pop(TempListNode**list){
  pool_enter_critical();
    if(!list){
       ERROR(ERR_EMPTY);
       pool_exit_critical();
       return NULL;
    }
    if(!(*list)){
      pool_exit_critical();
      return NULL;
    }
    TempListNode *obj=(*list);
    (*list)=obj->next;
    if((*list)) (*list)->pre=NULL;
    obj->next=NULL;
    obj->pre=NULL;
    pool_exit_critical();
    return obj;
}
int MemoryPool_expansion(MemoryPool*pool){
       MemoryChunk*chunk=chunk_create(pool);
       if(!chunk){
        ERROR(ERR_OPT,"无法创建数据链");
        return 0;
       }
     if(!pool->freelist){
      ERROR(ERR_OPT,"严重错误,创建了chunk无法插入使用");
      return 0;
     }
     return 1;
}
void chunk_add_idle(MemoryChunk*chunk,MemoryPool*pool){
  //放会之后如果全空闲
      TempList_erase(&pool->buys_chunk,&chunk->node);
      TempList_push(&pool->free_chunk,&chunk->node);
      MemoryPool_lesse(pool);
}
void chunk_sub_idle(MemoryChunk*chunk,MemoryPool*pool){
  //本来是全新空闲拿取一个之后就满足这个条件
 
  pool_enter_critical();
  if(chunk->free_count==pool->block_num-1){
    pool->chunk_idle--;
    pool_exit_critical();
    TempList_erase(&pool->free_chunk,&chunk->node);
    TempList_push(&pool->buys_chunk,&chunk->node);
    return ;
 }
 pool_exit_critical();
 
}
//缩小内存池
int MemoryPool_lesse(MemoryPool*pool){
    //此时删除一个
      TempListNode *delete_node=TempList_pop(&pool->free_chunk);
      if(delete_node){
        MemoryChunk *delete_chunk=my_container_of(MemoryChunk,node,delete_node);
        chunk_destory(&delete_chunk,pool);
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
      pool_exit_critical();//000000000000000000
      TempList_push(&pool->freelist,node);
     
    }
    
    TempList_push(&pool->free_chunk,&chunk->node);
    pool_enter_critical();//11111111111111
    chunk->free_count=pool->block_num;
    pool->chunk_idle++;
    pool->chunk_num++;
    pool_exit_critical();//000000000000000000
    #if OBSERVER_MODE
    pool->observer.chunk_current_count++;
    pool->observer.chunk_peak_count=MAX(pool->observer.chunk_peak_count,pool->observer.chunk_current_count);
    pool->observer.block_current_count+=pool->block_num;
    pool->observer.free_block_count+=pool->block_num;
    pool->observer.block_peak_count=MAX(pool->observer.block_current_count,pool->observer.block_peak_count);
    #endif
   
  
    return chunk;
}
int chunk_destory(MemoryChunk**chunk,MemoryPool *pool){
       if(!(*chunk)||!pool){
        ERROR(ERR_PTR_NULL);
        return 0;
       }
  
       //这个要释放的数据链要先从这个空闲链表中删除
       deal_freelist(*chunk,pool);
       //释放这个数据链
       
       pool_enter_critical();//11111111111111
      if((*chunk)){
        free(*chunk);
       *chunk=NULL;
       pool->chunk_num--;
       pool->chunk_idle--;
      }
       pool_exit_critical();//000000000000000000
       #if OBSERVER_MODE
       pool->observer.chunk_current_count--;
       pool->observer.block_current_count-=pool->block_num;
       pool->observer.free_block_count-=pool->block_num;
       #endif
       return 1;
}
void deal_freelist(MemoryChunk *chunk,MemoryPool *pool){
  if(!chunk){
    ERROR(ERR_PTR_NULL);
    return ;
  }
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
      TempList_erase(&pool->freelist,node);
    }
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
  TempListNode *cur =pool->free_chunk;
  while(cur){
    MemoryChunk *chunk =my_container_of(MemoryChunk,node,cur);
    int ret=chunk_check(chunk,pool);
    if(ret==0) return ret;
    cur=cur->next;
  }
  cur =pool->buys_chunk;
  while(cur){
    MemoryChunk *chunk =my_container_of(MemoryChunk,node,cur);
    int ret=chunk_check(chunk,pool);
    if(ret==0) return ret;
    cur=cur->next;
  }
  return 1;
  #endif
}