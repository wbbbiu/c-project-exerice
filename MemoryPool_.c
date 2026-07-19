#include "MemoryPool_.h"
static void* MemoryPool_alloc(MemoryPool **pool);
static int   MemoryPool_free(MemoryPool **pool, void *obj);
static void  MemoryPool_destory(MemoryPool **pool);
static void TempList_push(TempListNode **list, TempListNode *node, MemoryPool *pool);
static TempListNode* TempList_pop(TempListNode **list, MemoryPool *pool);

static MemoryPoolOpt opt = {
    .alloc   = MemoryPool_alloc,
    .free    = MemoryPool_free,
    .destory = MemoryPool_destory
};

MemoryPool* create_MemoryPool(size_t block_size, size_t count) {
    //计算出内存池+数据大小
    size_t total_size = sizeof(MemoryPool) + count * (block_size)+sizeof(MemoryBlock)*count;
    MemoryPool *pool = malloc(total_size);
    if (!pool) {
        ERROR(ERR_PTR_NULL);
        return NULL;
    }
    //初始化一些信息
    pool->block_size = block_size;
    pool->block_num  = count;
    pool->free_count = 0;
    pool->freelist   = NULL;
    pool->opt        = opt;
    //这个blocks需要分配，
    pool->blocks=(MemoryBlock*)pool->space;
    pool->data=(char*)(pool->space+count*sizeof(MemoryBlock));
    MemoryBlock *current;
    void *data;
    for (size_t i = 0; i < count; i++) {
        data=(char*)(pool->data)+i*block_size;//取出第i个数据地址
        current=&pool->blocks[i];
        current->data=data;//软链接指向
        //插入空闲
        TempList_push(&pool->freelist, &current->node, pool);
    }
    pthread_cond_init(&pool->list_empty,NULL);
    pthread_mutex_init(&pool->list_mutex,NULL);
    return pool;
}

static void* MemoryPool_alloc(MemoryPool **pool) {
    
    if (!pool || !(*pool)) {
        ERROR(ERR_PTR_NULL);
        return NULL;
    }
    pthread_mutex_lock(&(*pool)->list_mutex);
    while (!(*pool)->freelist) {
       pthread_cond_wait(&(*pool)->list_empty,&((*pool)->list_mutex));
    }
    //弹出一个空闲节点
    TempListNode *node = TempList_pop(&(*pool)->freelist, *pool);
    if (!node) return NULL;
    //推导到这个block的地址访问软链接
    pthread_mutex_unlock(&(*pool)->list_mutex);
    return my_container_of(MemoryBlock, node, node)->data;
}

static int MemoryPool_free(MemoryPool **pool, void *obj) {
  
    if (!pool || !(*pool) || !obj) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    pthread_mutex_lock(&(*pool)->list_mutex);
    // 通过 obj 地址反推 block 索引
    size_t index = ((char*)obj - (*pool)->data) / (*pool)->block_size;
    MemoryBlock *block = &(*pool)->blocks[index];
    //将这个块加入空闲
    TempList_push(&(*pool)->freelist, &block->node, *pool);
    pthread_cond_signal(&(*pool)->list_empty);
    pthread_mutex_unlock(&(*pool)->list_mutex);
    return 1;
}

static void MemoryPool_destory(MemoryPool **pool) {
    if (!pool || !(*pool)) return;
    if((*pool)->free_count!=(*pool)->block_num){
        ERROR(ERR_OPT,"当前内存池还有内存未归还");
        return;
    }
    pthread_mutex_destroy(&(*pool)->list_mutex);
    pthread_cond_destroy(&((*pool)->list_empty));
    free(*pool);
    *pool = NULL;
}

static void TempList_push(TempListNode **list, TempListNode *node, MemoryPool *pool) {
    node->next = *list;
    *list = node;
    pool->free_count++;
}

static TempListNode* TempList_pop(TempListNode **list, MemoryPool *pool) {
    if (!(*list)) {
        ERROR(ERR_EMPTY);
        return NULL;
    }
    TempListNode *obj = *list;
    *list = obj->next;
    pool->free_count--;
    return obj;
}