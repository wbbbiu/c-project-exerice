#ifndef LIST_H
#define LIST_H
#include"Error.h"
#include"Func.h"
typedef struct ListNode ListNode;
typedef struct List List;
typedef struct ListOpt ListOpt;
typedef struct ListIterator ListIterator;
typedef struct ListIteratorOpt ListIteratorOpt;
struct ListNode{
  ListNode*next;
  size_t elem_size;
  char data[];
};
struct ListOpt{
    //销毁链表
void (*destory)(List**list);
//从前面插入
int (*push_back)(List*list,void *data,size_t elem_size);
//从后面插入
int (*push_front)(List*list,void *data,size_t elem_size);
//从后面删除
int (*pop_back)(List *list);
//从前面删除
int (*pop_front)(List *list);
//访问首元素
void* (*front)(const List *list);
//访问末尾元素
void* (*back)(const List *list);
//迭代器初始化
void (*iterator_init)( List *list);
};
struct ListIteratorOpt{
    void *(*next)(ListIterator *ite);
    int  (*has_next)(const ListIterator *ite);
};
struct ListIterator{
    ListNode*current;
    ListIteratorOpt opt;
};
struct List{
    ListNode *head;
    ListNode *tail;
    size_t elem_size;
    ListOpt opt;
    ListIterator* iterator;
    size_t len;
};
List *create_List(size_t elem_size);
#define NODE(value) &(typeof(value)){value},sizeof(typeof(value))
#define Create_List(type) create_List(sizeof(type));
#endif
