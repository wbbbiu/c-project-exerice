#ifndef BACK_LIST_H
#define BACK_LIST_H
#include<stdint.h>
#include<stddef.h>
#include<ctype.h>
#include<arpa/inet.h>
#include"project_def.h"
#include"BackListConfig.h"
typedef struct BackList BackList;
typedef struct BackNode BackNode;

struct BackNode{
    uint32_t ip;
    uint8_t state;
};
/*
*黑名单,这个地方存储下所有的黑名单ip,并使用这个哈希表进行查询
*这个ip就是这个哈希表的key,而这个state就是这个哈希表的value,分别有三种情况
*EMPTY:空闲,未被占用
*OCCUPIED:已被占用,正在被使用
*DELETE:已被删除,正在被删除,引入这个DELETE是因为这个DELETE和EMPTY都是这个没有使用但是
*EMPTY是代表是这个位置没被写入,是断了不会再往后,查询的时候遇见这个就不在往下查询,
*而DELETE是代表这个ip被删除了,但是这个位置还是占用的,查询的时候遇见这个就不在往下查询
*为了保证这个查询效率这个地方我们需要保证这个负载因子是0.5左右,所有当这个占用大于这个表大小一半的时候我们就需要重构这个哈希表
*/
struct BackList{
    uint16_t use_count;
    uint16_t del_count;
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