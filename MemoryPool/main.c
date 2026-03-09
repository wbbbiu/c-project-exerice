#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>
#include "MemoryPool.h"
#define THREAD_NUM 8
#define OPS_PER_THREAD 1000
typedef struct ThreadArg{
    MemoryPool *pool;
    int thread_id;
    int success_count;
}ThreadArg;
typedef struct Student{
    int id;
    char name[6];
}Student;
typedef struct Grade{
    int id;
    int math_score,English_score,Chinese;
}Grade;
void* thread_alloc_free(void *arg){
    ThreadArg *targ = (ThreadArg*)arg;
    MemoryPool *pool = targ->pool;
    
    for(int i = 0; i < OPS_PER_THREAD; i++){
        Grade *g = pool->opt.alloc(pool);
        if(!g) continue;
        // 写入数据验证不被其他线程破坏
        g->id = targ->thread_id;
        g->math_score = targ->thread_id;
        // 短暂持有后释放
        assert(g->id == targ->thread_id);
        assert(g->math_score == targ->thread_id);
        pool->opt.free(pool, g);
        targ->success_count++;
    }
    return NULL;
}

void thread_test(){
    printf("多线程测试-----------------\n");
    
    MemoryPool *pool = Create_MenoryPool(Grade, 20);
    
    pthread_t threads[THREAD_NUM];
    ThreadArg args[THREAD_NUM];
    
    for(int i = 0; i < THREAD_NUM; i++){
        args[i].pool = pool;
        args[i].thread_id = i;
        args[i].success_count = 0;
        pthread_create(&threads[i], NULL, thread_alloc_free, &args[i]);
    }
    
    for(int i = 0; i < THREAD_NUM; i++){
        pthread_join(threads[i], NULL);
    }
    
    // 验证总操作数
    int total = 0;
    for(int i = 0; i < THREAD_NUM; i++){
        total += args[i].success_count;
    }
    printf("总操作次数: %d 期望: %d\n", total, THREAD_NUM * OPS_PER_THREAD);
    
    // 验证最终状态，所有内存应该归还
    pool->opt.observer(pool);
    assert(pool->chunk_num == pool->chunk_idle);
    
    pool->opt.destory(&pool);
    assert(!pool);
    printf("多线程测试成功-----------------\n");
}
pthread_mutex_t mempool_mutex = PTHREAD_MUTEX_INITIALIZER;

void base_test(){
    printf("基本功能测试-----------------\n");
    MemoryPool *stu=Create_MenoryPool(Student,20);
    MemoryPool *grades=Create_MenoryPool(Grade,15);
    assert(stu);
    assert(grades);
    printf("创建成功----------------\n");
    Student *stu_ptr[20];
    for(int i=0;i<20;i++){
        stu_ptr[i]=stu->opt.alloc(stu);
        
        stu_ptr[i]->id=i;
        char name[12]="aaa";
        strcpy(stu_ptr[i]->name,name);
    }
    printf("stu alloc成功\n");
    for(int i=0;i<20;i++){
        printf("stu %d %s\n",stu_ptr[i]->id,stu_ptr[i]->name);
    }
    stu->opt.observer(stu);
    Grade *gras[15];
    for(int i=0;i<15;i++){
        gras[i]=grades->opt.alloc(grades);
        gras[i]->id=i;
        gras[i]->Chinese=i;
        gras[i]->English_score=i;
        gras[i]->math_score=i;
    }
    printf("grad alloc成功\n");
    for(int i=0;i<15;i++){
        printf("grade %d %d %d %d\n",gras[i]->id,gras[i]->English_score,gras[i]->Chinese,gras[i]->math_score);
    }
    grades->opt.observer(grades);
    printf("alloc成功----------------\n");
    for(int i=0;i<15;i++){
        grades->opt.free(grades,gras[i]);
    }
    for(int i=0;i<20;i++){
        stu->opt.free(stu,stu_ptr[i]);
    }
    printf("free成功----------------\n\n");
    stu->opt.observer(stu);
    grades->opt.observer(grades);
    for(int i=0;i<25;i++){
        Grade *temp=grades->opt.alloc(grades);
        grades->opt.free(grades,temp);
    }
    printf("反复使用测试成功----------------\n\n");
    Student *s[40];
    for(int i=0;i<40;i++){
        s[i]=stu->opt.alloc(stu);
    }
    stu->opt.observer(stu);
    for(int i=0;i<40;i++){
        stu->opt.free(stu,s[i]);
    }
    stu->opt.observer(stu);
    stu->opt.destory(&stu);
    grades->opt.destory(&grades);
    assert(!stu);
    assert(!grades);
    printf("基本使用测试成功----------------\n");

}
void expand_test(){
    MemoryPool *stu_pool=Create_MenoryPool(Student,20);
    Student *stu=stu_pool->opt.alloc(stu_pool);
    char *name="1234578910";
    strcpy(stu->name,name);
    int ret=stu_pool->opt.check(stu_pool);
    assert(!ret);
    printf("canary检测----------------\n");
    char* test_free=(char*)stu+1;
    assert(!stu_pool->opt.free(stu_pool,test_free));
    printf("magic 野指针检测----------------------\n");
    ret=1;
    ret=stu_pool->opt.free(stu_pool,stu);
    assert(ret);
    ret=stu_pool->opt.free(stu_pool,stu);
    assert(!ret);
    printf("double free检测----------------------\n");
    stu=stu_pool->opt.alloc(stu_pool);
    char *str_name="12345";
    //注意地址是8位的需要减6才能测试
    strcpy((char*)stu-6,str_name);
    ret=stu_pool->opt.check(stu_pool);
    assert(!ret);
    printf("magic 向前检测----------------------\n");
    stu_pool->opt.destory(&stu_pool);
    stu_pool->opt.free(stu_pool,stu);
    stu_pool->opt.destory(&stu_pool);
}
void stress_test(){
    MemoryPool *pool=Create_MenoryPool(Grade,20);
    pool->opt.observer(pool);
    Grade *grades[10000];
    for(int i=0;i<10000;i++){
        grades[i]=pool->opt.alloc(pool);
    }
    pool->opt.observer(pool);
    for(int i=0;i<10000;i++){
        pool->opt.free(pool,grades[i]);
    }
    
    pool->opt.observer(pool);
    pool->opt.destory(&pool);
}
void robustness_test(){
    printf("鲁棒性测试-----------------\n");
    
    // 1. NULL传入各接口
    assert(!MemoryPool_alloc(NULL));
    assert(!MemoryPool_free(NULL, NULL));
    printf("NULL指针检测通过\n");
    
    // 2. 非法参数创建
    assert(!create_MemoryPool(0, 10));
    assert(!create_MemoryPool(sizeof(int), 0));
    assert(!create_MemoryPool(0, 0));
    printf("非法参数检测通过\n");
    
    // 3. free空指针
    MemoryPool *pool = Create_MenoryPool(Student, 10);
    assert(!MemoryPool_free(pool, NULL));
    
    // 4. destory NULL
    MemoryPool_destory(NULL);  // 不能崩溃
    printf("destory NULL检测通过\n");
    
    pool->opt.destory(&pool);
    printf("鲁棒性测试成功-----------------\n");
}
int main()
{
//     base_test();
//     printf("base_test******************************\n");
//    expand_test();
//    printf("expand_test******************************\n");
//    stress_test();
//    printf("strss_test******************************\n");
    // robustness_test();
    thread_test();
    return 0;
}