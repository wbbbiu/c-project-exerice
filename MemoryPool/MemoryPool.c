#include"MemoryPool.h"
//获取一个对象的内存
void* MemoryPool_alloc(MemoryPool*pool);
//获取释放一个对象的内存，传入对象指针
int MemoryPool_free(MemoryPool*pool,void* obj);
//销毁内存池
void MemoryPool_destory(MemoryPool**pool);
//链表添加,传入添加节点
void TempList_push(TempListNode**list,TempListNode *node);
//扩大这个内存池
int MemoryPool_expansion(MemoryPool*pool);
//缩小内存池
int MemoryPool_lesse(MemoryPool*pool);
//链表删除
TempListNode* TempList_pop(TempListNode**list);
//数据链检查更新是否空闲
void chunk_add_idle(MemoryChunk*chunk,MemoryPool*pool);
void chunk_sub_idle(MemoryChunk*chunk,MemoryPool*pool);
MemoryChunk *chunck_create(MemoryPool *pool);
void deal_freelist(TempListNode **list,MemoryChunk *chunk);
int chunck_destory(MemoryChunk**chunk,MemoryPool *pool);
static MemoryPoolOpt opt={
    .alloc=MemoryPool_alloc,
    .destory=MemoryPool_destory,
    .free=MemoryPool_free
};
//实现部分
//创建内存池
MemoryPool* create_MemoryPool(size_t block_size,size_t count){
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
      pool->data_chunk=NULL;
      pool->opt=opt;
      pool->chunk_num=0;
      pool->chunk_idle=0;
      //创建一个数据链并加入
      MemoryChunk *ret=chunck_create(pool);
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
      //如果没有空闲开始扩充
      if(!pool->freelist){
      int ret=MemoryPool_expansion(pool);
      if(ret==0)                                    
        return NULL;
      }
      //取出空闲节点
      TempListNode*node=TempList_pop(&pool->freelist);
      //找到所属数据链
      MemoryChunk *chunk=node->owern;
      //数据链空闲内存-1
      chunk->free_count--;
      //查看是否从全新空闲数据链拿取的
      chunk_sub_idle(chunk,pool);
      node->is_free=0;
     return (void*)((char*)node+sizeof(TempListNode));
}
//获取释放一个对象的内存，传入对象指针
int MemoryPool_free(MemoryPool*pool,void* obj){
    if(!pool){
        ERROR(ERR_PTR_NULL);
        return 0;
      }
      //拿到空闲节点
      TempListNode* node=(TempListNode*)((char*)obj-sizeof(TempListNode));
      if(node->is_free){
        return 0;
      }
      node->is_free=1;
      MemoryChunk *chunk=node->owern;
      //所属者空闲+1
      chunk->free_count++;
      //放回
      TempList_push(&pool->freelist,node);
      //是否成就新的空闲节点
      chunk_add_idle(chunk,pool);
      return 1;
}
//销毁内存池
void MemoryPool_destory(MemoryPool**pool){
    if(!(*pool)){
        return ;
    }
   
// 销毁前打印数据

    if((*pool)->chunk_num!=(*pool)->chunk_idle){
      ERROR(ERR_OPT,"当前内存池有未归还资源");
      return ;
    }
    TempListNode *cur =(*pool)->data_chunk;

    while((*pool)->data_chunk){
      TempListNode *node=TempList_pop(&(*pool)->data_chunk);
      MemoryChunk *chunk=my_container_of(MemoryChunk,node,node);
      chunck_destory(&chunk,*pool);
      free(chunk);
      chunk=NULL;
    }
    free(*pool);
    pool=NULL;
    
}
//链表添加,传入添加节点
void TempList_push(TempListNode**list,TempListNode *node){
  if(!node){
    ERROR(ERR_PTR_NULL);
    return ;
  }
    node->next=(*list);
    (*list)=node;
}
//链表删除
TempListNode* TempList_pop(TempListNode**list){
    if(!(*list)){
       ERROR(ERR_EMPTY);
       return NULL;
    }
    TempListNode *obj=(*list);
    (*list)=obj->next;
    obj->next=NULL;
    return obj;
}
int MemoryPool_expansion(MemoryPool*pool){
       MemoryChunk*chunk=chunck_create(pool);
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
   if(chunk->free_count==pool->block_num){
      pool->chunk_idle++;
      return ;
   }
}
void chunk_sub_idle(MemoryChunk*chunk,MemoryPool*pool){
  //本来是全新空闲拿取一个之后就满足这个条件
  if(chunk->free_count==pool->block_num-1){
    pool->chunk_idle--;
    return ;
 }
}
//缩小内存池
int MemoryPool_lesse(MemoryPool*pool){
   if(pool->chunk_idle>1){
    //此时删除一个
      TempListNode *delete_node=pool->data_chunk;
      MemoryChunk *delete_chunk=my_container_of(MemoryChunk,node,delete_node);
      //如果头结点就可以删除直接删除返回,只删除一个
      if(delete_chunk->free_count==pool->block_num){
        pool->data_chunk=delete_node->next;
        chunck_destory(&delete_chunk,pool);
        return 1;
      }
      //头结点以外的节点删除
      while(delete_node->next){
          TempListNode *temp_node=delete_node->next;
          MemoryChunk *temp_chunk=my_container_of(MemoryChunk,node,temp_node);
          //数据链全空闲
          if(temp_chunk->free_count==pool->block_num){
            chunck_destory(&temp_chunk,pool);
            delete_node->next=temp_node->next;
            return 1;
          }
          delete_node=delete_node->next;
      }
      return 0;
      
   }
   return 0;
}
MemoryChunk *chunck_create(MemoryPool *pool){
  if(!pool){
    ERROR(ERR_PTR_NULL);
    return NULL;
   }
    //创建数据链
    size_t total_size=sizeof(MemoryChunk)+(sizeof(TempListNode)+pool->block_size)*pool->block_num;
    MemoryChunk *chunk=(MemoryChunk*)malloc(total_size);
    if(!chunk){
      free(pool);
      ERROR(ERR_MEM);
      return NULL;
    }
    //加入数据链到这个内存池
    TempList_push(&(pool->data_chunk),&chunk->node);
    //每个节点的跳跃就是节点+数据
    size_t junp=sizeof(TempListNode)+pool->block_size;
    for(int i=0;i<pool->block_num;i++){
      //第一个就是从space开始然后每次跳跃i个跳跃点
      TempListNode *node=(TempListNode*)((char*)chunk->space+i*junp);
      node->owern=chunk;
      TempList_push(&pool->freelist,node);
    }
    pool->chunk_idle++;
    pool->chunk_num++;
    return chunk;
}
int chunck_destory(MemoryChunk**chunk,MemoryPool *pool){
       if(!(*chunk)||!pool){
        ERROR(ERR_PTR_NULL);
        return 0;
       }
     
       //这个要释放的数据链要先从这个空闲链表中删除
       deal_freelist(&pool->freelist,*chunk);
       //释放这个数据链
       free(*chunk);
       *chunk=NULL;
       pool->chunk_num--;
       pool->chunk_idle--;
       return 1;
}
void deal_freelist(TempListNode **list,MemoryChunk *chunk){
  TempListNode *delete_node=*list;
  //如果头结点属于我们要删除的数据链就可以删除直接删除返回
  
  while(delete_node&&delete_node->owern==chunk){
      *list=delete_node->next;
      delete_node=*list;
  }
  if(!delete_node){
    return ;
  }
 
  while(delete_node->next){
    
      TempListNode *temp_node=delete_node->next;
      if(temp_node->owern==chunk){
        delete_node->next=temp_node->next;
       
      }else{
        delete_node=delete_node->next;
      }
  }
}