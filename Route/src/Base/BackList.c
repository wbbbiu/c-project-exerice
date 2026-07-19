#include "Base/BackList.h"
BackNode old_list[BACK_LIST_SIZE];
// 重新构建黑名单,将所有ip重新插入黑名单
int BackList_Rebuild(BackList *list)
{
    memcpy(old_list, list->list, sizeof(old_list)); // 备份旧表
    memset(list->list, 0, sizeof(list->list));      // 清空(EMPTY)
    list->use_count = 0;
    list->del_count = 0;
    for (int i = 0; i < BACK_LIST_SIZE; i++) {
        if (old_list[i].state == OCCUPIED) {
            BackList_Insert(list, old_list[i].ip); // 只重新插入有效数据，DELETE的自然被丢弃
        }
    }
    return 1;
}
int BackList_Insert(BackList *list, uint32_t ip)
{
    if (!list) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    if (list->use_count >= BACK_LIST_SIZE / 2) {
        printf("黑名单已满,请删除一部分在添加\n");
        return 0;
    }
    // 如果占用大于这个表大小一半,删除数目也算占用因为会影响查询的跳跃,我们就需要重构这个哈希表
    // 并且需要避免这个del_count是0,因为这个地方重构其实就是去除这个del的占位,如果del_count是0,
    //  那么你重构不会有任何减少反而会在重构中使用这个insert导致无限递归
    if (list->del_count > 0 && list->use_count + list->del_count >= BACK_LIST_SIZE / 2) {
        BackList_Rebuild(list);
    }
    uint32_t h1 = ip % BACK_LIST_SIZE, h2 = 1 + ip % (BACK_LIST_SIZE - 1U);
    uint32_t index = h1;
    BackNode *back_list = list->list;
    int del_index = -1;
    for (int i = 0; i < BACK_LIST_SIZE; i++) {
        if (back_list[index].state == EMPTY) {
            back_list[index].ip = ip;
            back_list[index].state = OCCUPIED;
            list->use_count++;
            return index;
        }
        if (back_list[index].state == OCCUPIED && back_list[index].ip == ip) {
            return index;
        }
        if (back_list[index].state == DELETE) {
            del_index = index;
        }
        index = (index + h2) % BACK_LIST_SIZE;
    }
    if (del_index != -1) {
        back_list[del_index].ip = ip;
        back_list[del_index].state = OCCUPIED;
        list->use_count++;
    }
    return 0;
}
int BackList_Load(BackList *list)
{
    if (!list) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    FILE *file = fopen(BACKLIST_PATH, "a+");
    if (!file) {
        ERROR(ERR_OPT, "文件打开失败");
    }
    char buf[128];
    while (fgets(buf, sizeof(buf), file)) {
        char *line = buf;
        while (*line && isspace(*line))
            line++;
        if (*line == '\0' || *line == '\n')
            continue;
        buf[strlen(buf) - 1] = '\0';
        uint32_t ip;
        int ret = inet_pton(AF_INET, line, &ip);
        if (ret > 0) {
            BackList_Insert(list, ip);
        }
    }
    return 1;
}
int BackList_Store(BackList *list)
{
    if (!list) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    FILE *file = fopen(BACKLIST_PATH, "w+");
    if (!file) {
        ERROR(ERR_OPT, "文件打开失败");
        return 0;
    }
    BackNode *back_list = list->list;
    for (int i = 0; i < BACK_LIST_SIZE; i++) {
        if (back_list[i].state == OCCUPIED) {
            char buf[18];
            inet_ntop(AF_INET, &back_list[i].ip, buf, sizeof(buf));
            fprintf(file, "%s\n", buf);
        }
    }
    return 1;
}
int BackList_Query(BackList *list, uint32_t ip)
{
    if (!list) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    uint32_t h1 = ip % BACK_LIST_SIZE, h2 = 1 + ip % (BACK_LIST_SIZE - 1U);
    uint32_t index = h1;
    BackNode *back_list = list->list;
    for (int i = 0; i < BACK_LIST_SIZE; i++) {
        if (back_list[index].state == EMPTY) {
            return 0;
        }
        if (back_list[index].state == OCCUPIED && back_list[index].ip == ip) {
            return index;
        }
        index = (index + h2) % BACK_LIST_SIZE;
    }
    return 0;
}
int BackList_Show(BackList *list)
{
    if (!list) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    BackNode *back_list = list->list;
    for (int i = 0; i < BACK_LIST_SIZE; i++) {
        if (back_list[i].state == OCCUPIED) {
            char buf[18];
            printf("%d\n", i);
            inet_ntop(AF_INET, &back_list[i].ip, buf, sizeof(buf));
            printf("%s\n", buf);
        }
    }
    return 1;
}
// 删除指定ip
int BackList_Del(BackList *list, uint32_t ip)
{
    if (!list) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    int ret = BackList_Query(list, ip);
    if (ret == 0) {
        return 0;
    }
    list->list[ret].state = DELETE;
    list->list[ret].ip = 0;
    list->use_count--;
    list->del_count++;
    return 1;
}
int BackList_Init(BackList *list)
{
    if (!list) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    memset(list, 0, sizeof(BackList));
    return 1;
}