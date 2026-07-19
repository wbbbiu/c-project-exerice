#include"TimerWheel.h"
//传入这个定时器，执行任务，任务需要参数，间隔时间，任务重复次数,w无限重复使用FORERVE
uint32_t Timer_Wheel_submit_task(TimerWheel *timer,void *(*task)(void*),void *arg,int timeout,int repeat);
//给出这个任务id删除这个任务,删除成功返回0，失败返回传入id
uint32_t Timer_Wheel_cancel_task(TimerWheel *timer,uint32_t id);
//时间轮到达触发定时器
void Timer_Wheel_tick(TimerWheel*timer);
//展示这个软件定时器信息
void Timer_Wheel_show(const TimerWheel *timer);
//软件定时器的销毁
void Time_Wheel_destory(TimerWheel **timer);
// //运行软件定时器
// void Timer_Wheel_Run(TimerWheel *timer);
// //暂停
void Timer_Wheel_Stop(TimerWheel *timer);
uint16_t Timer_Node_del(TimerNode **list,TimerNode *node,int model);
void Timer_Node_run(TimerNode *node,TimerWheel *timer);
void Timer_Node_Resubmit(TimerNode *node,TimerWheel *timer,uint16_t cur_slot);

static TimerWheelOpt opt={
  .cancel_task=Timer_Wheel_cancel_task,
  .submit_task=Timer_Wheel_submit_task,
  .destory=Time_Wheel_destory,
  .show=Timer_Wheel_show,
  // .tick_run=Timer_Wheel_Run,
  .Stop=Timer_Wheel_Stop,
  .tick=Timer_Wheel_tick
};
static inline void timer_wait(uint32_t tm){
     TIMER_WAIT(tm);
}

//根据这个精度和这个，槽数进行初始化
TimerWheel *Create_Timer_Wheel(uint16_t precision_ms,uint16_t slot_num){
    if(precision_ms<=0){
      ERROR(ERR_ARGS,"精度必须大于0");
      return NULL;
    }
    if(!slot_num){
      ERROR(ERR_ARGS,"槽数不能为0");
      return NULL;
    }
   int pos=31-__builtin_clz(slot_num);
   slot_num=(uint16_t)(1U<<pos);
    TimerWheel *timer=malloc(sizeof(TimerWheel)+slot_num*sizeof(TimerNode));
    if(!timer){
       ERROR(ERR_MEM);
       return NULL;
    }
    memset(timer->timer_map,0,sizeof(timer->timer_map));
    timer->active_count=0;
    timer->current_slot=0;
    timer->index=1;
    timer->slot_num=slot_num;
    timer->tick_ms=precision_ms;
    timer->triggle_count=0;
    timer->is_shut=0;
     timer->opt=opt;
    for(int i=0;i<slot_num;i++){
      timer->slot[i]=NULL;
    }
    return timer;
}
//
//提交任务创建节点推算出所属槽，并插入初始化的节点
uint32_t Timer_Wheel_submit_task(TimerWheel *timer,void *(*task)(void*),void *arg,int timeout,int repeat){
  if(!timer){
    ERROR(ERR_PTR_NULL);
    return 0;
  }
  if(repeat==0){//返回id是|index|版本号|除了这个立即执行的任务以外index都是从1开始不会出现小于uint16的数
     task(arg);
     return 1;
  }
    uint16_t belong_ticks=timeout/timer->tick_ms;//计算出相对时间
    uint16_t belong_slot=(timer->current_slot+belong_ticks)&(timer->slot_num-1);//计算出对应槽
    uint16_t slot_bit=31-__builtin_clz(timer->slot_num);//
    uint32_t belong_round=belong_ticks>>slot_bit;//计算round
    TimerNode *node=(TimerNode*)malloc(sizeof(TimerNode));
    if(node){
      //数据初始化
      node->arg=arg;
      node->callback=task;
      node->repeat=repeat;
      node->round=belong_round;
      node->timeout_ms=belong_ticks;
      //插入链表
      node->next=timer->slot[belong_slot];
      node->pre=NULL;
      if(timer->slot[belong_slot]) timer->slot[belong_slot]->pre=node;
      timer->slot[belong_slot]=node;
     //设置唯一id |id|版本号|,对应版本升级
     if(timer->timer_map[timer->index].version) timer->timer_map[timer->index].version++;
      uint16_t version=timer->timer_map[timer->index].version;
      timer->timer_map[timer->index].node=node;
      uint32_t id=timer->index<<16;
      id=id&(~((1U<<16)-1));
      id=id|version;
      if(timer->index==MAX_TIMERS){
        timer->index=1;
      }else{
        timer->index++;
      }
      timer->active_count++;
      return id;
    }
    return 0;
}
uint32_t Timer_Wheel_cancel_task(TimerWheel *timer,uint32_t id){
  if(!timer){
    ERROR(ERR_PTR_NULL);
    return id;
  }
  if(id==1){//这个本身就是及时任务马上执行不会加入管理，所以没有删除操作
    return 0;
  }
  //推演这个index和版本
  uint16_t index=(uint16_t)(id>>16);
  uint16_t version=(uint16_t)(id&0xffff);
  //如果为空代表这个id对应已经删除并且没有更新
  if(timer->timer_map[index].node==NULL){
    return id;
  }
  //可能没有删除但是我们对比是不是同一个版本
  if(timer->timer_map[index].version!=version){
    return id;
  }
  //节点状态设置为删除
  timer->timer_map[index].node->repeat=0;
  timer->timer_map[index].node=NULL;
  return 0;
}
void Timer_Wheel_tick(TimerWheel*timer){
  if(timer->is_shut){
    return ;
  }
  uint16_t slot_index=timer->current_slot++;//取出当前时间槽
   timer->current_slot=timer->current_slot&(timer->slot_num-1);//然后更新当前槽
   TimerNode *cur=timer->slot[slot_index];//取出槽
   while(cur){//遍历
    //拷贝当前节点,并更改遍历指向因为这个过程我们会有删除节点
    //所以这个节点更改需要再前面否则cur可能被删除无法更改
        TimerNode *opt_node=cur;
        cur=cur->next;
        //这个节点该删除了
         if(opt_node->repeat==0){
          Timer_Node_del(&timer->slot[slot_index],opt_node,1);
          timer->active_count--;
          opt_node=NULL;
          continue;
         }
         if(opt_node->round==0){
          //运行这个节点
         Timer_Node_run(opt_node,timer);
         if(opt_node->repeat){
          Timer_Node_Resubmit(opt_node,timer,slot_index);
         }//使用完之后如果该删除就删除否则复用
         else{
          Timer_Node_del(&timer->slot[slot_index],opt_node,1);
          opt_node=NULL;
          timer->active_count--;
          timer->triggle_count++;
         }
         }else{
          opt_node->round--;
         }
         
   }
}
void Timer_Wheel_show(const TimerWheel *timer){
  printf("软件定时器时间精度:%hu,槽数为:%u\n",timer->tick_ms,timer->slot_num);
  printf("使用情况-------\n");
  printf("当前排队任务数：%hu--------------------\n",timer->active_count);
  printf("当前累计完成数：%u--------------------\n",timer->triggle_count);
}
void Time_Wheel_destory(TimerWheel **timer){
      if(!timer||!(*timer)){
        return ;
      }
      for(int i=0;i<(*timer)->slot_num;i++){
        while((*timer)->slot[i]){
          TimerNode *temp=(*timer)->slot[i];
          (*timer)->slot[i]=temp->next;
          if((*timer)->slot[i])(*timer)->slot[i]->pre=NULL;
          free(temp);
        }
      }
      free(*timer);
      *timer=NULL;
}
// void Timer_Wheel_Run(TimerWheel *timer){
//      while(1){
//          if(timer->is_shut){
//           break;
//          }
//         timer_wait(timer->tick_ms);
//         Timer_Wheel_tick(timer);
//      }
// }
void Timer_Wheel_Stop(TimerWheel *timer){
   timer->is_shut=1;
}
uint16_t Timer_Node_del(TimerNode **list,TimerNode *node,int model){
     if(!list||!node){
      ERROR(ERR_PTR_NULL);
      return 0;
     }
     if(!(*list)){
      ERROR(ERR_EMPTY);
      return 0;
     }
     if((*list)==node){
      *list=node->next;
      if(*list) (*list)->pre=NULL;
      if(model)
      free(node);
     }else{
      if(node->pre) node->pre->next=node->next;
      if(node->next) node->next->pre=node->pre;
      if(model)
      free(node);
     }
    
     return 1;
}
void Timer_Node_run(TimerNode *node,TimerWheel *timer){
  if(!node||!timer){
    ERROR(ERR_PTR_NULL);
    return ;
  }
  node->callback(node->arg);
  node->repeat--;
}
void Timer_Node_Resubmit(TimerNode *node,TimerWheel *timer,uint16_t cur_slot){
  if(!node||!timer){
    ERROR(ERR_PTR_NULL);
    return ;
  }
  uint16_t new_slot=(timer->current_slot+node->timeout_ms)&(timer->slot_num-1);
  if(new_slot!=cur_slot){
    Timer_Node_del(&timer->slot[cur_slot],node,0);
    node->next=timer->slot[new_slot];
    node->pre=NULL;
    timer->slot[new_slot]=node;
  }
}