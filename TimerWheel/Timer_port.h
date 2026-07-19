#ifndef TIMER_PORT_H
#define TIMER_PORT_H
#include<time.h>
//初始化定时器
#ifndef TIMER_MAKE
#define TIMER_MAKE() 
#endif

//使用定时器
#ifndef TIMER_WAIT
#define TIMER_WAIT(tm) do{\
    struct timespec ts={\
        .tv_sec=tm/1000,\
        .tv_nsec=(tm%1000)*1000000 \
    };\
    clock_nanosleep(CLOCK_MONOTONIC, 0, &ts, NULL);\
}while(0)
#endif
#endif