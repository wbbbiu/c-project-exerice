#include"base/NAT.h"
//对于这个查询的时候更新这个位置，维护保证这个链表前面是最久没使用的
static void reflush(NAT *nat,int index);
//拿出这个当前空闲链表中空闲的对象的下标
static int NAT_pop(NAT *nat);
//LRU思想直接将这个忙碌理解中最久的踢出并加入空闲
static int NAT_LRU(NAT *nat);
static int remove_wanhash(NAT *nat,int index,int key);
static int remove_hanhash(NAT *nat,int index,int key);
static int remove_wanhash(NAT *nat,int index,int key){
   //从Wan哈希中删除
   int pre_wan=nat->entrys[index].wan_pre;
   int next_wan=nat->entrys[index].wan_next;
   if(pre_wan!=-1) nat->entrys[pre_wan].next=next_wan;
   else nat->wanhash[key]=next_wan;
   if(next_wan!=-1) nat->entrys[next_wan].pre=pre_wan;
   
   nat->entrys[index].wan_next=-1;
   nat->entrys[index].wan_pre=-1;
   nat->entrys[index].Lan_=-1;
}
static int remove_hanhash(NAT *nat,int index,int key){
    int pre_lan=nat->entrys[index].lan_pre;
    int next_lan=nat->entrys[index].lan_next;
    if(pre_lan!=-1) nat->entrys[pre_lan].next=next_lan;
   else nat->lanhash[key]=next_lan;
   if(next_lan!=-1) nat->entrys[next_lan].pre=pre_lan;
    nat->entrys[index].lan_next=-1;
    nat->entrys[index].lan_pre=-1;
}
int NAT_LRU(NAT *nat){
    if(!nat){
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    int opt_count=NAT_MAX/100;//踢出百分之一81个
    for(int i=0;i<opt_count;i++){
        int head=nat->buyslist;//取出当前忙碌节点
        int head_next=nat->entrys[head].next;//和头节点下一个节点
        //从忙碌中删除，头节点,下一个节点往前走
       if(head_next!=-1)nat->entrys[head_next].pre=-1;
       nat->buyslist=head_next;
       if(nat->buyslist==-1) nat->tail=-1;
       int key_lan=nat->entrys[head].Lan_&(NAT_MOD-1);
       int key_wan=nat->entrys[head].Wan_&(NAT_MOD-1);
       remove_hanhash(nat,head,key_lan);
       remove_wanhash(nat,head,key_wan);
       //加入空闲链表,从头结点加入
       if(nat->freelist!=-1) nat->entrys[nat->freelist].pre=head; 
       nat->entrys[head].pre=-1;
       nat->entrys[head].next=nat->freelist;
       nat->freelist=head;
       nat->used_c--;
    }
    return -1;
}
int NAT_pop(NAT *nat){
    if(!nat){
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    int ret=-1;
    if(nat->freelist>=0){
        //从空闲从取出到这个忙碌
        ret=nat->freelist;
        int head=nat->entrys[ret].next;
        nat->freelist=head;
        if(head!=-1)nat->entrys[head].pre=-1;
        //加入忙碌
        int tail=nat->tail;
        if(tail==-1){
            nat->buyslist=ret;
        }
        if(tail!=-1)nat->entrys[tail].next=ret;
        nat->entrys[ret].pre=tail;
        nat->entrys[ret].next=-1;
        nat->tail=ret;
        nat->used_c++;
    }else{
        return -1;
    }
    return ret;
}
void NAT_init(NAT *nat){
    nat->buyslist=-1;
    int port=PORT_BEGIN;
    for(int i=0;i<NAT_MAX;i++){
        nat->entrys[i].Wan_=port++;
        nat->entrys[i].pre=i-1;
        nat->entrys[i].next=i+1==NAT_MAX?-1:i+1;
    }
    nat->freelist=0;
    nat->tail=-1;
    nat->used_c=0;
    memset(nat->lanhash,-1,sizeof(nat->lanhash));
    memset(nat->wanhash,-1,sizeof(nat->wanhash));
}

int WAN_query(NAT *nat,uint16_t key){
    if(!nat){
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    int h=key&(NAT_MOD-1);
    int index=nat->wanhash[h];
    for(;index>=0;index=nat->entrys[index].wan_next){
        if(nat->entrys[index].Wan_==key){
            reflush(nat,index);
           return index;
        }
    }
    return -1;
}
int LAN_query(NAT *nat,uint64_t key){
    if(!nat){
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    int h=key&(NAT_MOD-1);
    int index=nat->lanhash[h];
    for(;index>=0;index=nat->entrys[index].lan_next){
        if(nat->entrys[index].Lan_==key){
            reflush(nat,index);
           return index;
        }
    }
    return -1;
}
int NAT_insert(NAT *nat,uint32_t ip,uint16_t port){
    if(!nat){
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    //提供ip和端口进行分配
     uint64_t key=(uint64_t)ip<<16|port;
     //没有端口了LRU重新获取资源
     if(nat->used_c==NAT_MAX){
        NAT_LRU(nat);
     }
     //有资源之后取出资源，给的是资源下标
     int index=NAT_pop(nat);
     int port_=nat->entrys[index].Wan_;
     nat->entrys[index].Lan_=key;
     int h1=port_&(NAT_MOD-1);
     nat->entrys[index].wan_next=nat->wanhash[h1];
     nat->wanhash[h1]=index;
     int h2=key&(NAT_MOD-1);
     nat->entrys[index].lan_next=nat->lanhash[h2];
     nat->lanhash[h2]=index;
     return 1;
}
static void reflush(NAT *nat,int index){
    if(!nat){
        ERROR(ERR_PTR_NULL);
        return ;
    }
    if(nat->tail==-1){
        ERROR(ERR_OPT,"空链表无需更新");
        return ;
    }
    //删除的位置自己衔接上
   
    int pre=nat->entrys[index].pre;
    int next=nat->entrys[index].next;
    if(index==nat->buyslist){
        nat->buyslist=next;
    }
    if(pre!=-1) nat->entrys[pre].next=next;
    if(next!=-1) nat->entrys[next].pre=pre;
    //然后衔接在末尾
    nat->entrys[nat->tail].next=index;
    nat->entrys[index].pre=nat->tail;
    nat->entrys[index].next=-1;
    nat->tail=index;
}