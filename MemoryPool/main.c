#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/time.h>    // 替换为这个
#include <time.h>        // 确保也有这个
#include "MemoryPool.h"
#define THREAD_NUM 8
#define OPS_PER_THREAD 1000
// 获取当前时间，单位纳秒
static inline long get_time_ns(){
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000000L + ts.tv_nsec;
}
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
void benchmark_test(){
    printf("benchmark测试-----------------\n");
    
    const int COUNT = 100000;  // 测试次数
    long start, end;
    
    // ===== 测试内存池 =====
    MemoryPool *pool = Create_MenoryPool(Grade, 64);
    Grade *ptrs[64];
    
    start = get_time_ns();
    for(int i = 0; i < COUNT; i++){
        // 填满一个chunk然后全部释放，模拟真实使用场景
        for(int j = 0; j < 64; j++){
            ptrs[j] = pool->opt.alloc(pool);
        }
        for(int j = 0; j < 64; j++){
            pool->opt.free(pool, ptrs[j]);
        }
    }
    end = get_time_ns();
    
    long pool_total = end - start;
    long pool_avg = pool_total / (COUNT * 64);
    printf("内存池: 总耗时=%ldms 单次alloc平均=%ldns\n",
           pool_total/1000000, pool_avg);
    
    pool->opt.destory(&pool);
    
    // ===== 测试系统malloc =====
    Grade *mptrs[64];
    
    start = get_time_ns();
    for(int i = 0; i < COUNT; i++){
        for(int j = 0; j < 64; j++){
            mptrs[j] = malloc(sizeof(Grade));
        }
        for(int j = 0; j < 64; j++){
            free(mptrs[j]);
        }
    }
    end = get_time_ns();
    
    long malloc_total = end - start;
    long malloc_avg = malloc_total / (COUNT * 64);
    printf("系统malloc: 总耗时=%ldms 单次alloc平均=%ldns\n",
           malloc_total/1000000, malloc_avg);
    
    // ===== 计算提升比例 =====
    printf("平均延迟提升: %.1f%%\n",
           (double)(malloc_avg - pool_avg) / malloc_avg * 100);
    
    printf("benchmark测试完成-----------------\n");
}
void benchmark_latency_test(){
    printf("延迟测试-----------------\n");
    
    const int COUNT = 10000;
    MemoryPool *pool = Create_MenoryPool(Grade, 64);
    
    long pool_max = 0, malloc_max = 0;
    long start, end, cost;
    
    // 内存池最大延迟
    for(int i = 0; i < COUNT; i++){
        start = get_time_ns();
        Grade *g = pool->opt.alloc(pool);
        end = get_time_ns();
        cost = end - start;
        if(cost > pool_max) pool_max = cost;
        pool->opt.free(pool, g);
    }
    
    // malloc最大延迟
    for(int i = 0; i < COUNT; i++){
        start = get_time_ns();
        Grade *g = malloc(sizeof(Grade));
        end = get_time_ns();
        cost = end - start;
        if(cost > malloc_max) malloc_max = cost;
        free(g);
    }
    
    printf("内存池最大延迟: %ldns\n", pool_max);
    printf("malloc最大延迟: %ldns\n", malloc_max);
    printf("最大延迟提升: %.1f%%\n",
           (double)(malloc_max - pool_max) / malloc_max * 100);
    
    pool->opt.destory(&pool);
    printf("延迟测试完成-----------------\n");
}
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
    // canary检测
    {
        MemoryPool *pool = Create_MenoryPool(Student, 20);
        Student *stu = pool->opt.alloc(pool);
        strcpy(stu->name, "1234578910");  // 越界写
        assert(!pool->opt.check(pool));
        printf("canary检测通过\n");
        pool->opt.free(pool, stu);        // 先归还
        pool->opt.destory(&pool);         // 再销毁
    }
    
    // magic野指针检测
    {
        MemoryPool *pool = Create_MenoryPool(Student, 20);
        Student *stu = pool->opt.alloc(pool);
        char *fake = (char*)stu + 1;
        assert(!pool->opt.free(pool, fake));
        printf("magic野指针检测通过\n");
        pool->opt.free(pool, stu);
        pool->opt.destory(&pool);
    }
    
    // double-free检测
    {
        MemoryPool *pool = Create_MenoryPool(Student, 20);
        Student *stu = pool->opt.alloc(pool);
        assert(pool->opt.free(pool, stu));
        assert(!pool->opt.free(pool, stu));
        printf("double free检测通过\n");
        pool->opt.destory(&pool);
    }
    
    // magic向前越界检测
    {
        MemoryPool *pool = Create_MenoryPool(Student, 20);
        Student *stu = pool->opt.alloc(pool);
        strcpy((char*)stu - 6, "12345");
        assert(!pool->opt.check(pool));
        printf("magic向前检测通过\n");
        pool->opt.free(pool, stu);
        pool->opt.destory(&pool);
    }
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
    assert(!pool->opt.free(pool, NULL));
    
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
//   printf("expand_test******************************\n");
//    stress_test();
//   printf("strss_test******************************\n");
//   robustness_test();
//     thread_test();
     benchmark_test();
     benchmark_latency_test();
    return 0;
}