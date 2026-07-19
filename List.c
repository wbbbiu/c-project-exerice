#include"List.h"

//销毁链表
void destory_List(List**list);
//销毁链表节点
void destory_ListNode(ListNode **list);
//创建链表
ListNode*create_ListNode(void*data,size_t elem_size);
//从前面插入
int push_back_List(List*list,void *data,size_t elem_size);
//从后面插入
int push_front_List(List*list,void *data,size_t elem_size);
//从后面删除
int pop_back_List(List *list);
//从前面删除
int pop_front_List(List *list);
//访问首元素
void* front_List(const List *list);
//访问末尾元素
 void* bakc_List(const List *list);
//迭代器初始化
void List_iterator_init(List *list);
//迭代器遍历
void *List_iterator_next(ListIterator *ite);
//迭代器下一个元素是否存在
int List_iterator_has_next(const ListIterator *ite);

const static ListIteratorOpt iterator_opt={
    .next=List_iterator_next,
    .has_next=List_iterator_has_next
 };
 const static ListOpt opt={
    .back=bakc_List,
    .destory=destory_List,
    .front=front_List,
    .iterator_init=List_iterator_init,
    .pop_back=pop_back_List,
    .pop_front=pop_front_List,
    .push_back=push_back_List,
    .push_front=push_front_List,
 };

//函数定义部分
//传入元素字节大小的创建链表.并初始化迭代器，链表长度等信息
List *create_List(size_t elem_size){
    List *list=(List*)malloc(sizeof(List));
    if(!list){
        ERROR(ERR_MEM);
        return NULL;
    }
    list->elem_size=elem_size;
    list->head=(ListNode*)malloc(sizeof(ListNode));
    if(!list->head){
        free(list);
      ERROR(ERR_MEM);
      return NULL;
    }
    list->tail=list->head;
    list->len=0;
    list->opt=opt;
    list->iterator=(ListIterator*)malloc(sizeof(ListIterator));
    if(!list->iterator){
        free(list);
        ERROR(ERR_MEM);
        return NULL;
    }
    list->iterator->current=list->head;
    list->iterator->opt=iterator_opt;
    return list;
}
//先依次释放对应节点在释放链表
void destory_List(List**list){
   if(!(*list)){
    ERROR(ERR_EMPTY);
    return ;
   }
   while((*list)->head!=(*list)->tail){
      pop_front_List(list);
   }
   free((*list)->head);
   (*list)->head=NULL;
   free((*list));
   (*list)=NULL;
}
//当这个引用个数是1的时候释放保证资源访问安全
void destory_ListNode(ListNode **node){
      if(!(*node)){
        return ;
      }
        free((*node));
        (*node)=NULL;
     
}
//创建一个节点,并初始化数据以及这个引用个数
ListNode*create_ListNode(void*data,size_t elem_size){
    if(!data||!elem_size){
       ERROR(ERR_ARGS);
        return NULL;
    }
    ListNode *node=(ListNode*)malloc(sizeof(ListNode)+elem_size);
    if(!node){
        ERROR(ERR_EMPTY);
        return NULL;
    }
    memcpy(node->data,data,elem_size);
    node->elem_size=elem_size;
    node->next=NULL;
    return node;
}
int push_back_List(List*list,void *data,size_t elem_size){
    if(!list){
        ERROR(ERR_EMPTY);
        return 0;
    }
    if(!data){
        ERROR(ERR_PTR_NULL);
    }
    ListNode *node=create_ListNode(data,elem_size);
    if(!node){
        ERROR(ERR_OPT);
        return 0;
    }
    if(list->head==list->tail){
       list->head->next=node;
       list->tail=node;
    }else{
        list->tail->next=node;
        list->tail=node;
    }
    list->len++;
    return 1;
    
}
int push_front_List(List*list,void *data,size_t elem_size){
    if(!list||!data){
        ERROR(ERR_EMPTY);
        return 0;
    }
    if(!data){
        ERROR(ERR_PTR_NULL);
    }
    ListNode *node=create_ListNode(data,elem_size);
    if(!node){
        ERROR(ERR_OPT);
        return 0;
    }
    if(list->len==0||list->tail==list->head){
        list->head->next=node;
        list->tail=node;
    }else{
        node->next=list->head->next;
        list->head->next=node;
    }
    list->len++;
    return 1;
}
int pop_back_List(List *list){
    if(!list){
        ERROR(ERR_EMPTY);
        return 0;
    }
    if(list->tail==list->head){
        ERROR(ERR_EMPTY);
        return 0;
    }
   else{
        ListNode *it=list->head;
        while(it->next!=list->tail){
            it=it->next;
        }
        ListNode *node=list->tail;
        destory_ListNode(&node);
        list->tail=it;
        list->tail->next=NULL;
    }
    list->len--;
    return 1;

}
int pop_front_List(List *list){
    if(!list){
        ERROR(ERR_EMPTY);
        return 0;
    }
    if(list->tail==list->head){
        ERROR(ERR_EMPTY);
        return 0;
    }
    else{
        ListNode *node=list->head->next;
        list->head->next=node->next;
        destory_ListNode(&node);        
    }
    list->len--;
    return 1;

}
void* front_List(const List *list){
    if(!list){
        ERROR(ERR_EMPTY);
        return NULL;
    }
    if(list->tail->next==NULL){
        ERROR(ERR_EMPTY);
        return NULL;
    }
    else {
      return list->head->next->data;
    }

}
void* bakc_List(const List *list){
    if(!list){
        ERROR(ERR_EMPTY);
        return NULL;
    }
    if(list->tail->next==NULL){
        ERROR(ERR_EMPTY);
        return NULL;
    }
    else {
      return list->tail->data;
    }
}
void List_iterator_init(List*list){
    if(!list){
        ERROR(ERR_EMPTY);
        return;
    }
    list->iterator->current=list->head;
    
}
void *List_iterator_next(ListIterator *ite){
    if(!ite){
        ERROR(ERR_EMPTY);
        return NULL;
    }
    ite->current=ite->current->next;
    return ite->current->data;
}
int List_iterator_has_next(const ListIterator *ite){
    if(!ite){
        ERROR(ERR_EMPTY);
        return 0;
    }
    if(ite->current->next==NULL){
        return 0;
    }else{
        return 1;
    }
}
