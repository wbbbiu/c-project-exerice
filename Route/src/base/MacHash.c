#include"base/MacHash.h"
#include"DebugTool.h"
#include<string.h>
#include <ctype.h>
static ArpHashOpt opt={
    .Insert=ArpHash_Insert,
    .Query=ArpHash_Query
};

/*我们使用这个哈希表的方式来实现这个arp缓存的查询从而实现o(1)查询，并且使用双哈希避免冲突，因为我们数据是1024
而哈希数组大小是2011,这个哈希的那个什么值是0.5，我们对于任意一个数据它完全冲突的可能性很低
并且我们创建了一个先进先出的链表保证链表尾部是最近使用，因此我们可以通过删除链表头部来实现这个
LRU*/
//从这个缓存链表中删除指定节点
static int Cache_List_erase(ArpHash *hash,ArpEntry *entry);
//从缓存链表尾部插入指定节点
static int Cache_List_push(ArpHash *hash,ArpEntry *entry);
//缓存链表头部弹出
static ArpEntry *Cache_List_pop(ArpHash *hash);
//LRU 判断是否达到这个CACHE_MAC,如果达到将最久未使用删除百分之20
static int Cache_Judge(ArpHash *arphash);
//mac地址解析
static int parse_mac(char *mac_buf,unsigned char *mac);
uint16_t ArpHash_Init(ArpHash *hash){
    if(!hash){
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    hash->used_count=0;
    memset(hash->hash_table,0,sizeof(hash->hash_table));
    hash->opt=opt;
    hash->Cache_List=NULL;
    hash->tail=NULL;
    return 1;
}
//算出哈希值1
static inline uint32_t hash1(uint32_t value){
    return  value%MOD1;
}
//算出哈希值2
static inline uint32_t hash2(uint32_t value){
    return value%MOD2;
}
//哈希表给这个ip进行查询
 unsigned char *  ArpHash_Query(ArpHash *arphash,uint32_t ip){
      if(!arphash){
        ERROR(ERR_PTR_NULL);
        return NULL;
      }
      uint32_t h1=hash1(ip);
      uint32_t h2=hash2(ip);
      uint32_t index=h1;//算出这个哈希值
      for(int i=0;i<CHACE_SIZE;i++){//最多整个数组找过一遍
        ArpEntry *entry=&arphash->hash_table[index];//取出这个哈希值
        if(entry->state==EMPTY){//这个哈希值压根不存在，说明数压根没存进来，否则有空位肯定存
            return NULL;
        }
        if(entry->state==OCCUPIED&&entry->ip==ip){//有这个值并且key对应
          Cache_List_erase(arphash,entry);//从链表中删除
          Cache_List_push(arphash,entry);//重新插入其实就是为了变换位置
            return entry->mac;//返回查询到的mac地址
        }
        index=(index+h2)%CHACE_SIZE;//否则移动查找下一个
      }
      return NULL;
}
//返回值为0代表插入失败，为1代更新，为1以外的值是插入成功的ip
uint32_t ArpHash_Insert(ArpHash *arphash,uint32_t ip,unsigned char *mac){
     if(!arphash){
        ERROR(ERR_PTR_NULL);
        return 0;
     }
    uint32_t h1=hash1(ip);
    uint32_t h2=hash2(ip);
    uint32_t index=h1;
    #if TEST_DEBUG
    printf("插入的ip:");
    Pri_ip(ip);
      #endif
    
     for(int i=0;i<CHACE_SIZE;i++){
      ArpEntry *entry=&arphash->hash_table[index];
      if(entry->state==EMPTY||entry->state==DELETE){//如果是空的，有新的加入
        Cache_Judge(arphash);//先判断是否需要删除
        entry->ip=ip;//写入
        Cache_List_push(arphash,entry);
         memcpy(entry->mac,mac,6);
         return ip;
      }
      if(entry->state==OCCUPIED&&entry->ip==ip){//
        entry->ip=ip;
        Cache_List_erase(arphash,entry);
        Cache_List_push(arphash,entry);
        memcpy(entry->mac,mac,6);
        return 1;
      }
      index=(index+h2)%CHACE_SIZE;
     }
     return 0;
}
//从这个缓存链表中删除
int Cache_List_erase(ArpHash *hash,ArpEntry *entry){
   if(!hash||!entry){
    ERROR(ERR_PTR_NULL);
    return -1;
   }
   if(!(hash->Cache_List)){
    ERROR(ERR_PTR_NULL);
    return -1;
   }
   if(entry->state==EMPTY||entry->state==DELETE){
    ERROR(ERR_OPT,"删除节点不存在");
    return -1;
   }
   //删除的如果是头结点，头结点需要移动
    if(hash->Cache_List==entry){
      hash->Cache_List=entry->lru_next;
    }
    //删除的如果是尾部节点
    if(hash->tail==entry){
      hash->tail=entry->lru_pre;
    }
   if(entry->lru_pre) entry->lru_pre->lru_next=entry->lru_next;
   if(entry->lru_next) entry->lru_next->lru_pre=entry->lru_pre;
   hash->used_count--;
   entry->lru_next=NULL;
   entry->lru_pre=NULL;
   entry->state=DELETE;
   return 1;
}
//从缓存链表尾部插入
int Cache_List_push(ArpHash *hash,ArpEntry *entry){
  if(!hash){
    ERROR(ERR_PTR_NULL);
    return -1;
   }
   //插入只有是空的时候牵扯这个链表头节点
   if(hash->tail){
      hash->tail->lru_next=entry;
   }else{
     hash->Cache_List=entry;
   }
   //都是尾部插入所以涉及尾节点
   hash->tail=entry;
   hash->used_count++;
   entry->state=OCCUPIED;
   return 1;
}
//缓存链表头部弹出
ArpEntry *Cache_List_pop(ArpHash *hash){
  if(!hash){
    ERROR(ERR_PTR_NULL);
    return NULL;
  }
  if(!hash->Cache_List){
    ERROR(ERR_PTR_NULL);
    return NULL;
  }
  ArpEntry *entry=hash->Cache_List;
  //如果没有下一个节点其实弹出的就是尾节点和头节点，尾节点需要更改
  if(hash->Cache_List->lru_next==NULL){
    hash->tail=NULL;
    hash->Cache_List=NULL;
    return entry;
  }
   entry->lru_next->lru_pre=NULL;
   hash->Cache_List=entry->lru_next;
   hash->used_count--;
   entry->state=DELETE;
   return entry;
}
int Cache_Judge(ArpHash *arphash){
  if(!arphash){
    return -1;
  }
  if(arphash->used_count==CACHE_MAX){
    int n=CACHE_MAX/5;//满的时候删除百分之20
    while(n--){
      ArpEntry *entry=Cache_List_pop(arphash);//弹出
      entry->state=DELETE;
      entry->ip=0;
    }
  }
  return 1;
}
int ArpHash_Load(ArpHash *hash){
  FILE *file=fopen(CACHE_PATH,"a+");
  if(!file){
   ERROR(ERR_OPT);
   return -1;
  }
  char buf[128];
  while(fgets(buf,sizeof(buf),file)){
   char *line =buf;
   while(*line&&isspace((*line))) line++;
   if(*line=='#'||*line=='\n'){
       continue;
   }
   buf[strlen(buf)-1]='\0';
   char ip_buf[16],mac_buf[20];
   if(sscanf(line,"%15s %19s",ip_buf,mac_buf)!=2){
       ERROR(ERR_OPT);
       continue;
   }
   uint32_t ip;
   inet_pton(AF_INET,ip_buf,&ip);
   uint32_t i1,i2,i3,i4;
   if(sscanf(ip_buf,"%u.%u.%u.%u",&i1,&i2,&i3,&i4)!=4){
       continue;
   }
   if(i1>255||i2>255||i3>255||i4>255){
       continue;
   }
   unsigned char mac[6];
   if(parse_mac(mac_buf,mac)<0){
       continue;
   }
   if(hash->opt.Insert(hash,ip,mac)<0){
    
       printf("加入hash失败");
   }else{
    #if TEST_DEBUG
      printf("加入成功：---");
      printf("%s %s\n",ip_buf,mac_buf);
    #endif
       
   }
  }
  fclose(file);
  return 1;
}
int ArpHash_Store(ArpHash *hash){
   //打开缓存文件
   FILE *file=fopen(CACHE_PATH,"w+");
   if(!file){
    ERROR(ERR_OPT);
    return 0;
   }
   printf("写入配置文件------------\n");
   //去遍历这个哈希表，
   for(int i=0;i<CHACE_SIZE;i++){
    char buf_ip[16];
     if(hash->hash_table[i].state==OCCUPIED){//当前位置哈希有效
        // printf("%u\n",hash->hash_table[i].ip);
        inet_ntop(AF_INET,&hash->hash_table[i].ip,buf_ip,sizeof(buf_ip));//将ip转换为点分十进制
        char Mac_buf[20];
        const unsigned char *Mac=hash->hash_table[i].mac;
        //mac地址转换
        sprintf(Mac_buf,"%02X:%02X:%02X:%02X:%02X:%02X",Mac[0],Mac[1],Mac[2],Mac[3],Mac[4],Mac[5]);
        printf("%s %s\n",buf_ip,Mac_buf);
        fprintf(file,"%s %s\n",buf_ip,Mac_buf);
     }
   }
   fclose(file);
   return 1;
}

int parse_mac(char *mac_buf,unsigned char *mac){
   unsigned int m1,m2,m3,m4,m5,m6;
   sscanf(mac_buf,"%x:%x:%x:%x:%x:%x",&m1,&m2,&m3,&m4,&m5,&m6);
   if(m1>0xff||m2>0xff||m3>0xff||m4>0xff||m5>0xff||m6>0xff){
       printf("mac地址解析有误\n");
       return -1;
   }
   mac[0]=(unsigned char)m1;
   mac[1]=(unsigned char)m2;
   mac[2]=(unsigned char)m3;
   mac[3]=(unsigned char)m4;
   mac[4]=(unsigned char)m5;
   mac[5]=(unsigned char)m6;
   return 1;
}
