
#include"TimerWheel.h"
#include<pthread.h>
void* tick_thread(void *arg){
    TimerWheel *timer = (TimerWheel*)arg;
    while(!timer->is_shut){
        usleep(1000);  // 1ms
        timer->opt.tick(timer);
    }
    return NULL;
}
typedef struct Args{
    int x,y,z,q;
}Args;
void* Add(void *value){
    Args *args=(Args*)value;
    printf("Add=:%d\n",args->x++);
    fflush(stdout);  // 强制刷新
    return NULL;
}
void* Sub(void *value){
    Args *args=(Args*)value;
    printf("Sub=:%d\n",args->y++);
    fflush(stdout);  // 强制刷新
    return NULL;
}
void* Mul(void *value){
    Args *args=(Args*)value;
    printf("Mul=:%d\n",args->z++);
    fflush(stdout);  // 强制刷新
    return NULL;
}
void* MLL(void *value){
    Args *args=(Args*)value;
    printf("MLL=:%d\n",args->q++);
    fflush(stdout);  // 强制刷新
    return NULL;
}
typedef void * (*my_task)(void *);
int main(){
    TimerWheel *timer = Create_Timer_Wheel(1, 32);
    
    pthread_t tid;
    pthread_create(&tid, NULL, tick_thread, timer);
    
    Args args={.q=0,.x=0,.y=0,.z=0};
    
    // 只提交4个固定任务，结果可预测
    printf("提交Add 50ms后触发3次\n");
    timer->opt.submit_task(timer, Add, (void*)&args, 50, 3);
    
    printf("提交Sub 30ms后触发2次\n");
    uint32_t sub_id = timer->opt.submit_task(timer, Sub, (void*)&args, 30, 2);
    
    printf("提交Mul 80ms后触发4次\n");
    timer->opt.submit_task(timer, Mul, (void*)&args, 80, 4);
    
    // 故意取消Sub，验证cancel有效
    usleep(20000);  // 等20ms，Sub还没触发
    printf("取消Sub\n");
    timer->opt.cancel_task(timer, sub_id);
    
    // 等足够长时间让所有任务跑完
    // Add最后触发：50+50+50=150ms
    // Mul最后触发：80+80+80+80=320ms
    usleep(400000);  // 等400ms
    
    timer->opt.show(timer);
    
    timer->is_shut = 1;
    pthread_join(tid, NULL);
    timer->opt.destory(&timer);
    
    // 验证结果
    printf("\n期望结果：\n");
    printf("Add触发3次，x应该=%d\n", 3);
    printf("Sub被取消，y应该=%d\n", 0);
    printf("Mul触发4次，z应该=%d\n", 4);
    printf("\n实际结果：\n");
    printf("x=%d %s\n", args.x, args.x==3?"✅":"❌");
    printf("y=%d %s\n", args.y, args.y==0?"✅":"❌");
    printf("z=%d %s\n", args.z, args.z==4?"✅":"❌");
}
// int main(){
//     TimerWheel *timer = Create_Timer_Wheel(1, 32);
    
//     pthread_t tid;
//     pthread_create(&tid, NULL, tick_thread, timer);
//     my_task tasks[4]={Add,Sub,Mul,MLL};
//     Args args={.q=0,.x=0,.y=0,.z=0};
//     // 主线程反复提交取消
//     for(int i = 0; i < 100; i++){
//         uint32_t id = timer->opt.submit_task(timer, tasks[i%4], (void*)&args, i/2, 3);
//         usleep(rand() % 5000);
//         timer->opt.cancel_task(timer, id);
//     }
    
//     timer->is_shut = 1;
//     pthread_join(tid, NULL);
//     timer->opt.destory(&timer);
// }