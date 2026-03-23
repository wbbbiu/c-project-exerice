#ifndef BACK_LIST_H
#define BACK_LIST_H
#include<stdint.h>
#include<stddef.h>
#include<ctype.h>
#include<arpa/inet.h>
#include"project_def.h"
typedef struct BackList BackList;
typedef struct BackNode BackNode;
struct BackNode{
    uint32_t ip;
    uint8_t state;
};
struct BackList{
    uint16_t use_count;
    BackNode list[BACK_LIST_SIZE];
};
int BackList_Init(BackList *list);
//给出这个插入ip插入黑名单
int BackList_Insert(BackList *list, uint32_t ip);
//读取这个黑名单文件存入当前缓存区
int BackList_Load(BackList *list);
//将当前缓冲区黑名单写入文件
int BackList_Store(BackList *list);
//查询黑名单缓冲区中是否有这个ip
int BackList_Query(BackList *list,uint32_t ip);
//展示当前缓冲区
int BackList_Show(BackList *list);
//删除指定ip
int BackList_Del(BackList *list,uint32_t ip);
#endif