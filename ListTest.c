#include<stdio.h>
#include"List.h"
void Priint(List *list){
    list->opt.iterator_init(list);
    ListIterator *it=list->iterator;
    while(it->opt.has_next(it)){
        void *data=it->opt.next(it);
         printf("%d-->",*((int*)data));
    }
    printf("\n");
}
void test01(){
    List *list=Create_List(int);
    assert(list);
    printf("创建成功\n");
    list->opt.push_front(list,NODE(20));
    Priint(list);
    list->opt.push_front(list,NODE(68));
    Priint(list);
    list->opt.push_back(list,NODE(30));
    Priint(list);
    list->opt.push_back(list,NODE(90));
    Priint(list);
    list->opt.push_front(list,NODE(110));
    Priint(list);
    list->opt.pop_back(list);
    Priint(list);
    list->opt.pop_front(list);
    Priint(list);
    list->opt.destory(&list);
    assert(!list);
}
void PriChar(List *list){
    list->opt.iterator_init(list);
    ListIterator *it=list->iterator;
    while(it->opt.has_next(it)){
        void *data=it->opt.next(it);
         printf("%c-->",*((char*)data));
    }
    printf("\n");
}
void test02(){
    List *list=Create_List(char);
    assert(list);
    printf("创建成功\n");
    list->opt.push_front(list,NODE('x'));
    PriChar(list);
    list->opt.push_front(list,NODE('a'));
    PriChar(list);
    list->opt.push_back(list,NODE('d'));
    PriChar(list);
    list->opt.push_back(list,NODE('q'));
    PriChar(list);
    list->opt.push_front(list,NODE('g'));
    PriChar(list);
    list->opt.pop_back(list);
    PriChar(list);
    list->opt.pop_front(list);
    PriChar(list);
    list->opt.destory(&list);
    assert(!list);
}
int ListTest(){
   test01();
   printf("------int实现成功--------\n");
   test02();
}
#include <stdio.h>
#include <string.h>
#include "MemoryPool_.h"

typedef struct {
    int id;
    char name[32];
} TestObj;

void* thread_alloc_free(void *arg) {
    MemoryPool **pool = (MemoryPool**)arg;
    for (int i = 0; i < 5; i++) {
        TestObj *obj = (TestObj*)(*pool)->opt.alloc(pool);
        if (!obj) {
            printf("[线程] alloc 失败\n");
            continue;
        }
        obj->id = i;
        snprintf(obj->name, sizeof(obj->name), "obj_%d", i);
        printf("[线程] alloc  id=%d name=%s addr=%p\n", obj->id, obj->name, (void*)obj);
        (*pool)->opt.free(pool, obj);
        printf("[线程] free   id=%d addr=%p\n", obj->id, (void*)obj);
    }
    return NULL;
}

int MemoryPool_(void) {
    // 1. 基本创建
    MemoryPool *pool = Create_MemoryPool(TestObj, 4);
    if (!pool) {
        printf("创建内存池失败\n");
        return 1;
    }
    printf("=== 创建成功 block_size=%zu block_num=%zu ===\n\n",
           pool->block_size, pool->block_num);

    // 2. 基本 alloc/free
    printf("--- 基本 alloc/free ---\n");
    TestObj *a = pool->opt.alloc(&pool);
    TestObj *b = pool->opt.alloc(&pool);
    TestObj *c = pool->opt.alloc(&pool);
    printf("alloc a=%p b=%p c=%p free_count=%zu\n", (void*)a,(void*)b,(void*)c, pool->free_count);

    pool->opt.free(&pool, a);
    pool->opt.free(&pool, b);
    pool->opt.free(&pool, c);
    printf("free  后 free_count=%zu\n\n", pool->free_count);

    // 3. 用满内存池
    printf("--- 用满内存池(4块) ---\n");
    TestObj *objs[4];
    for (int i = 0; i < 4; i++) {
        objs[i] = pool->opt.alloc(&pool);
        printf("alloc objs[%d]=%p\n", i, (void*)objs[i]);
    }
    printf("free_count=%zu\n\n", pool->free_count);

    // 4. 归还所有
    printf("--- 归还所有 ---\n");
    for (int i = 0; i < 4; i++) {
        pool->opt.free(&pool, objs[i]);
    }
    printf("free_count=%zu\n\n", pool->free_count);

    // 5. 多线程测试
    printf("--- 多线程测试 ---\n");
    pthread_t t1, t2;
    pthread_create(&t1, NULL, thread_alloc_free, &pool);
    pthread_create(&t2, NULL, thread_alloc_free, &pool);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    printf("多线程结束 free_count=%zu\n\n", pool->free_count);

    // 6. 销毁
    printf("--- 销毁 ---\n");
    pool->opt.destory(&pool);
    printf("pool=%p (应为NULL)\n", (void*)pool);

    return 0;
}