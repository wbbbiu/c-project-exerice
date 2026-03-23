#ifndef CMD_H
#define CMD_H
#include<stdint.h>
#include"base/BackList.h"
#include"base/RowSocket.h"
/*
ip char * 黑名单添加
del char * 黑名单删除
show 展示当前黑名单
save 保存当前黑名单
host 查看主机信息
*/ 
void Start_Cmd(BackList *list,RowSocket *soc);
void help();
#endif