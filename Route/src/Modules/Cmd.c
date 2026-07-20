#include "Modules/Cmd.h"
void help()
{
    printf("back ip 拉黑这个ip\n");
    printf("del ip 从黑名单中删除这个ip\n");
    printf("show 展示当前黑名单\n");
    printf("save 保存当前黑名单\n");
    printf("host 展示路由器信息\n");
    printf("help 查看命令提示\n");
}
const char *commands[6] = {"back", "del", "show", "save", "host", "help"};
void Start_Cmd(BackList *list, Route *route)
{

    while (1) {
        char buf[128];
        fgets(buf, sizeof(buf), stdin);
        char command[64], arg[64];
        sscanf(buf, "%s %s", command, arg);
        int ret1 = 0;
        // int ret=0;
        for (int i = 0; i < 7; i++) {
            if (i >= 6) {
                printf("%s 这个命令不合法\n", buf);
                break;
            }
            if (strcmp(command, commands[i]) == 0) {
                switch (i) {
                    case 0:
                        uint32_t ip;
                        ret1 = inet_pton(AF_INET, arg, &ip);
                        if (ret1 == 0) {
                            printf("ip:%s 错误无法解析\n", arg);
                            continue;
                        }
                        BackList_Insert(list, ip);
                        //  printf("insert %d\n",ret);
                        break;
                    case 1:
                        ret1 = inet_pton(AF_INET, arg, &ip);
                        if (ret1 == 0) {
                            printf("ip:%s 错误无法解析\n", arg);
                            continue;
                        }
                        BackList_Del(list, ip);
                        // printf("del %d\n",ret);
                        break;
                    case 2:
                        BackList_Show(list);
                        // printf("show %d\n",ret);
                        break;
                    case 3:
                        BackList_Store(list);
                        // printf("load %d\n",ret);
                        break;
                    case 4:
                        Route_Show(route);
                        break;
                    case 5:
                        help();
                        break;
                    default:
                        break;
                }
                break;
            }
        }
    }
}