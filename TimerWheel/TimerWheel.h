#ifndef TIMER_WHEEL_H
#define TIMER_WHEEL_H
#include<stdio.h>
#include<stdint.h>
#include<unistd.h>
#include<stdlib.h>
#include"Error.h"
#include"Timer_port.h"
#include"Timer_default_port.h"
#ifndef MAX_TIMERS
#define MAX_TIMERS 129
#endif
#define FOREVER 0xffff
typedef struct TimerMapInfo TimerMapInfo;
typedef struct TimerNode TimerNode;
typedef struct TimerWheelOpt TimerWheelOpt;
typedef struct TimerWheel TimerWheel;
struct TimerMapInfo{
    TimerNode *node;//指向节点
    uint16_t version;//当前版本
};
struct TimerNode{
    uint16_t repeat;//代表这个任务重复次数，如果是uint16的最大值那么就是永远重复
    uint16_t timeout_ms;//超时时间
    uint32_t round;//第多少轮
    void *(*callback)(void*arg);
    void *arg;
    TimerNode *next;
    TimerNode *pre;
};
struct TimerWheelOpt{
    uint32_t (*submit_task)(TimerWheel *timer,void *(*task)(void*),void *arg,int timeout,int repeat);
    uint32_t (*cancel_task)(TimerWheel *timer,uint32_t id);
    void (*show)(const TimerWheel *timer);
    void (*destory)(TimerWheel **timer);
    void (*tick)(TimerWheel*timer);
    void (*Stop)(TimerWheel *timer);
};
struct TimerWheel{
    uint16_t index;
    uint16_t is_shut;
     uint16_t slot_num;//槽数
     uint16_t tick_ms;//精度
     uint16_t current_slot;//当前槽位置
     uint16_t active_count;//当前激活任务数
     uint32_t triggle_count;//已经触发的个数
     TimerMapInfo timer_map[MAX_TIMERS];//这个映射关系
     TimerWheelOpt opt;
     TimerNode *slot[];
};
//选择这个时间精度是多少ms，槽的数目只能是2的n次方不是话会自动舍弃低位变成2的n次方
TimerWheel *Create_Timer_Wheel(uint16_t precision_ms,uint16_t slot_num);
#endif