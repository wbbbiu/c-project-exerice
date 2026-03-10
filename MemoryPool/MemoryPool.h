#ifndef MEMORY_POOL_H
#define MEMORY_POOL_H
#include"Func.h"
#include"Error.h"
#include<stdlib.h>
#include"mempool_port.h"
#include"mempool_default_config.h"
#include<stdint.h>
typedef enum Chunk_State{
    CHUNK_STATE_FULL,
    CHUNK_STATE_EMPTY,
    CHUNK_STATE_PARTIAL
}Chunk_State;
typedef struct MemoryPool MemoryPool;
typedef struct MemoryPoolOpt MemoryPoolOpt;
typedef struct MemoryChunk MemoryChunk;
typedef struct TempListNode TempListNode;
/*
设计思路使用这个内存池MemoryPool内部是数据链MenoryChunk在下一层是数据块
其中的空闲链表代表空闲数据块，每次o(1)的删除和弹出，
数据链的设计是为了实现拓展和删除，当一个数据链全部为空闲并且空闲数据链数量大于1那么删除这个数据链，空闲大于1是避免抖动
第一版非固定大小内存池
*/
//侵入式链表
struct TempListNode{
    #if MEMPOOL_CHECK_FREE
    uint8_t state;
    #endif
    TempListNode *next;
    //TempListNode *pre;
    MemoryChunk *owern;
    #if MEMPOOL_MAGIC
    uint32_t magic;
    #endif
};

//内存池操作，函数表
struct MemoryPoolOpt{
    void* (*alloc)(MemoryPool*pool);
    //获取释放一个对象的内存，传入对象指针
    int (*free)(MemoryPool*pool,void* obj);
    //销毁内存池
    void (*destory)(MemoryPool**pool);
    void (*observer)(const MemoryPool *pool);
   int (*check)(const MemoryPool*pool);
};
//数据链存放数据链
struct MemoryChunk{
    size_t free_count;
    TempListNode *freelist;
    
    MemoryChunk *next;
    MemoryChunk *pre;
    Chunk_State state;

    char space[];
};

typedef struct Observer{
    
    size_t alloc_count;//alloc次数
    size_t free_count;//free次数

    size_t block_current_count;//当前块的数目
    size_t block_peak_count;//块的数目的峰值
    size_t free_block_count;//空闲块数

    size_t chunk_current_count;//数据链数当前
    size_t chunk_peak_count;//数据链数峰值
}Observer;

//多个数据链组成的内存池
struct MemoryPool{
    MemoryPoolOpt opt;
    size_t block_size;
    size_t block_num;
    size_t chunk_num;
    size_t chunk_idle;
    MemoryChunk *parttical_chunk;//部分可用状态
    MemoryChunk *free_chunk;//全空闲状态
    MemoryChunk *buys_chunk;//全忙碌状态不可用
    #if OBSERVER_MODE
    Observer observer;
    #endif
};

MemoryPool* create_MemoryPool(size_t block_size,size_t count);
#define Create_MenoryPool(type,count) create_MemoryPool(sizeof(type),(count));
#endif