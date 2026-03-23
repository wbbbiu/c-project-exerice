#include"base/BackList.h"
int BackList_Insert(BackList *list, uint32_t ip){
    if(!list){
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    if(list->use_count==BACK_LIST_MAX){
        printf("黑名单已满,请删除一部分在添加\n");
        return 0;
    }
    uint32_t h1=ip%MOD1,h2=ip%MOD2;
    uint32_t index=h1;
    BackNode *back_list=list->list;
    for(int i=0;i<BACK_LIST_SIZE;i++){
       if(back_list[index].state==EMPTY||back_list[index].state==DELETE){
         back_list[index].ip=ip;
         back_list[index].state=OCCUPIED;
         list->use_count++;
         return index;
       }
       if(back_list[index].state==OCCUPIED&&back_list[index].ip==ip){
        return index;
       }
       index=(index+h2)%BACK_LIST_SIZE;
    }
    return 0;
}
int BackList_Load(BackList *list){
    if(!list){
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    FILE *file=fopen(BACKLIST_PATH,"a+");
    if(!file){
        ERROR(ERR_OPT,"文件打开失败");
    }
    char buf[128];
    while(fgets(buf,sizeof(buf),file)){
        char *line=buf;
        while(*line&&isspace(*line)) line++;
        if(*line=='\0'||*line=='\n') continue;
        buf[strlen(buf)-1]='\0';
        uint32_t ip;
        int ret=inet_pton(AF_INET,line,&ip);
        if(ret>0){
            BackList_Insert(list,ip);
        }
    }
    return 1;

}
int BackList_Store(BackList *list){
    if(!list){
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    FILE *file=fopen(BACKLIST_PATH,"w+");
    if(!file){
        ERROR(ERR_OPT,"文件打开失败");
        return 0;
    }
    BackNode *back_list=list->list;
    for(int i=0;i<BACK_LIST_SIZE;i++){
      if(back_list[i].state==OCCUPIED){
        char buf[18];
        inet_ntop(AF_INET,&back_list[i].ip,buf,sizeof(buf));
        fprintf(file,"%s\n",buf);
      }
    }
    return 1;
}
int BackList_Query(BackList *list,uint32_t ip){
    if(!list){
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    uint32_t h1=ip%MOD1,h2=ip%MOD2;
    uint32_t index=h1;
    BackNode *back_list=list->list;
    for(int i=0;i<BACK_LIST_SIZE;i++){
       if(back_list[index].state==EMPTY){
         return 0;
       }
       if(back_list[index].state==OCCUPIED&&back_list[index].ip==ip){
        return index;
       }
       index=(index+h2)%BACK_LIST_SIZE;
    }
    return 0;
}
int BackList_Show(BackList *list){
    if(!list){
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    BackNode *back_list=list->list;
    for(int i=0;i<BACK_LIST_SIZE;i++){
      if(back_list[i].state==OCCUPIED){
        char buf[18];
        printf("%d\n",i);
        inet_ntop(AF_INET,&back_list[i].ip,buf,sizeof(buf));
        printf("%s\n",buf);
      }
    }
    return 1;
}
//删除指定ip
int BackList_Del(BackList *list,uint32_t ip){
    if(!list){
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    int ret=BackList_Query(list,ip);
    if(ret==0){
        return 0;
    }
    list->list[ret].state=DELETE;
    list->list[ret].ip=0;
    return 1;
}
int BackList_Init(BackList *list){
    if(!list){
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    memset(list,0,sizeof(BackList));
    return 1;
}