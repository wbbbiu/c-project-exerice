#ifndef MEMORY_POOL__H
#define MEMORY_POOL__H
#include "Func.h"
#include "Error.h"
#include <stdlib.h>
#include<pthread.h>
typedef struct MemoryPool MemoryPool;
typedef struct MemoryPoolOpt MemoryPoolOpt;
typedef struct MemoryBlock MemoryBlock;
typedef struct TempListNode TempListNode;
//链表的节点结构
struct TempListNode {
    TempListNode *next;
};
//存储每个块的信息，data只是软链接快速访问
struct MemoryBlock {
    TempListNode node;  
    char *data;
};
//内存池操作
struct MemoryPoolOpt {
    void* (*alloc)(MemoryPool **pool);
    int   (*free)(MemoryPool **pool, void *obj);
    void  (*destory)(MemoryPool **pool);
};
//内存池
struct MemoryPool {
    size_t block_size;//块大小
    size_t block_num;//块的个数
    size_t free_count;//空闲个数
    MemoryPoolOpt opt;//操作
    TempListNode *freelist;//空闲链表
    MemoryBlock* blocks;
    char* data;
    pthread_cond_t list_empty;
    pthread_mutex_t list_mutex;
    char space[];//内存块
};

MemoryPool* create_MemoryPool(size_t block_size, size_t count);
#define Create_MemoryPool(type, count) create_MemoryPool(sizeof(type), (count))
#endif