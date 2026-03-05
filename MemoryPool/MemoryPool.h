#ifndef MEMORY_POOL_H
#define MEMORY_POOL_H
#include"Func.h"
#include"Error.h"
#include<stdlib.h>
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
    TempListNode *next;
    MemoryChunk *owern;
    short is_free;
};

//内存池操作，函数表
struct MemoryPoolOpt{
    void* (*alloc)(MemoryPool*pool);
    //获取释放一个对象的内存，传入对象指针
    int (*free)(MemoryPool*pool,void* obj);
    //销毁内存池
    void (*destory)(MemoryPool**pool);
};
//数据链存放数据链
struct MemoryChunk{
    size_t free_count;
    TempListNode node;
    char space[];
};
//多个数据链组成的内存池
struct MemoryPool{
    size_t block_size;
    size_t block_num;
    MemoryPoolOpt opt;
    size_t chunk_num;
    size_t chunk_idle;
    TempListNode *freelist;
    TempListNode *data_chunk;
};
MemoryPool* create_MemoryPool(size_t block_size,size_t count);
#define Create_MenoryPool(type,count) create_MemoryPool(sizeof(type),(count));
#endif