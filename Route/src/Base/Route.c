#include "Base/Route.h"

// 展示网卡信息
int Route_Show(Route *route)
{
    if (!route) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    for (int i = 0; i < route->iface_count; i++) {
        char buf[20];
        printf("IP: %s\n", inet_ntop(AF_INET, &route->infos[i].ip, buf, sizeof(buf)));
        printf("Netmask: %s\n", inet_ntop(AF_INET, &route->infos[i].mask, buf, sizeof(buf)));
        printf("Index: %d\n", route->infos[i].id);
        printf("MAC: %02x:%02x:%02x:%02x:%02x:%02x\n\n", route->infos[i].mac[0], route->infos[i].mac[1],
               route->infos[i].mac[2], route->infos[i].mac[3], route->infos[i].mac[4], route->infos[i].mac[5]);
    }
    return 1;
}
static int Bind_Socket(Route *route)
{
    // 2.为每个网卡创建原始套接字并绑定
    route->epoll_fd = epoll_create1(0);
    if (route->epoll_fd < 0) {
        ERROR(ERR_OPT, "epoll创建失败");
        return -1;
    }
    for (int i = 0; i < route->iface_count; i++) {
        int fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
        if (fd < 0) {
            ERROR(ERR_OPT, "原始套接字创建失败");
            for (int j = 0; j < i; j++) {
                close(route->infos[j].fd);
                route->infos[j].fd = -1;
            }
            close(route->epoll_fd);
            route->epoll_fd = -1;
            return -1;
        }
        // 绑定到指定网卡
        struct sockaddr_ll sll;
        memset(&sll, 0, sizeof(sll));
        sll.sll_family = AF_PACKET;
        sll.sll_ifindex = route->infos[i].id;
        sll.sll_protocol = htons(ETH_P_ALL);
        if (bind(fd, (struct sockaddr *)&sll, sizeof(sll)) < 0) {
            ERROR(ERR_OPT, "套接字绑定失败");
            close(fd);
            for (int j = 0; j < i; j++) {
                close(route->infos[j].fd);
                route->infos[j].fd = -1;
            }
            close(route->epoll_fd);
            route->epoll_fd = -1;
            return -1;
        }
        route->infos[i].fd = fd;

        // 注册到epoll
        struct epoll_event ev;
        ev.events = EPOLLIN;
        ev.data.ptr = &route->infos[i];
        if (epoll_ctl(route->epoll_fd, EPOLL_CTL_ADD, fd, &ev) < 0) {
            ERROR(ERR_OPT, "epoll注册失败");
            close(fd);
            route->infos[i].fd = -1;
            for (int j = 0; j <= i; j++) {
                if (route->infos[j].fd != -1) {
                    close(route->infos[j].fd);
                    route->infos[j].fd = -1;
                }
            }
            close(route->epoll_fd);
            route->epoll_fd = -1;
            return -1;
        }
    }
    return 1;
}
// 获取网卡信息，为每个网卡创建原始套接字并绑定
static int NetWork_Card_Init(Route *route, char *network)
{
    printf("传输过来的网卡名%s\n", network);
    // 1.创建一个临时套接字用于ioctl获取网卡信息
    int socketfd = socket(AF_INET, SOCK_STREAM, 0);
    if (socketfd < 0) {
        ERROR(ERR_OPT, "Route初始化失败");
        return -1;
    }
    struct ifreq reqs[MAX_IFACE];
    struct ifconf conf;
    conf.ifc_len = sizeof(reqs);
    conf.ifc_buf = (caddr_t)reqs;
    ioctl(socketfd, SIOCGIFCONF, &conf);
    route->iface_count = conf.ifc_len / sizeof(struct ifreq);
    for (int i = 0; i < route->iface_count; i++) {
        if (ioctl(socketfd, SIOCGIFADDR, &reqs[i]) == 0) {
            struct sockaddr_in *ip = (struct sockaddr_in *)&reqs[i].ifr_addr;
            printf("IP: %s\n", inet_ntoa(ip->sin_addr));
            route->infos[i].ip = ntohl(ip->sin_addr.s_addr);
        } else {
            ERROR(ERR_OPT, "ip获取失败");
            close(socketfd);
            return -1;
        }
        if (ioctl(socketfd, SIOCGIFNETMASK, &reqs[i]) == 0) {
            struct sockaddr_in *mask = (struct sockaddr_in *)&reqs[i].ifr_netmask;
            printf("Netmask: %s\n", inet_ntoa(mask->sin_addr));
            route->infos[i].mask = ntohl(mask->sin_addr.s_addr);
        } else {
            ERROR(ERR_OPT, "子网掩码获取失败");
            close(socketfd);
            return -1;
        }
        if (ioctl(socketfd, SIOCGIFINDEX, &reqs[i]) == 0) {
            route->infos[i].id = reqs[i].ifr_ifindex;
            printf("Index: %d\n", reqs[i].ifr_ifindex);
        } else {
            ERROR(ERR_OPT, "网卡索引获取失败");
            close(socketfd);
            return -1;
        }
        if (ioctl(socketfd, SIOCGIFHWADDR, &reqs[i]) == 0) {
            memcpy(route->infos[i].mac, reqs[i].ifr_hwaddr.sa_data, 6);
            printf("MAC: %02x:%02x:%02x:%02x:%02x:%02x\n", route->infos[i].mac[0], route->infos[i].mac[1],
                   route->infos[i].mac[2], route->infos[i].mac[3], route->infos[i].mac[4], route->infos[i].mac[5]);
        } else {
            ERROR(ERR_OPT, "mac获取失败");
            close(socketfd);
            return -1;
        }
        // 记录wan网卡索引
        if (strcmp(reqs[i].ifr_name, network) == 0) {
            route->wan_index = route->infos[i].id;
            route->wan_i = i;
        }
    }
    close(socketfd);
    return 0;
}

Route *Route_Create(char *network)
{
    Route *route = (Route *)malloc(sizeof(Route));
    if (!route) {
        ERROR(ERR_MEM);
        return NULL;
    }
    memset(route, 0, sizeof(Route));
    route->iface_count = 0;
    route->is_shut = 0;
    // 初始化网卡信息,并记录这个WAN网卡索引和wan在数组中索引
    if (NetWork_Card_Init(route, network) < 0) {
        free(route);
        return NULL;
    }
    Bind_Socket(route);
    return route;
}

int Route_Init(Route *route, char *network)
{
    if (!route) {
        ERROR(ERR_PTR_NULL);
        return 0;
    }
    memset(route, 0, sizeof(Route));
    route->iface_count = 0;
    route->is_shut = 0;
    if (NetWork_Card_Init(route, network) < 0) {
        return 0;
    }
    return Bind_Socket(route);
}

int Route_Read(Route *route, unsigned char *buf, size_t size_, MacInfo **macinfo)
{
    struct epoll_event event;
    int nfds = epoll_wait(route->epoll_fd, &event, 1, -1);
    if (nfds <= 0) {
        return nfds;
    }
    *macinfo = (MacInfo *)event.data.ptr;
    struct sockaddr_ll sll;
    socklen_t sll_len = sizeof(sll);
    int w = recvfrom((*macinfo)->fd, buf, size_, 0, (struct sockaddr *)&sll, &sll_len);
    if (sll.sll_pkttype == PACKET_OUTGOING) {
        return 0;
    }
    return w;
}

int Route_SendIPMsg(Route *route, unsigned char *des_mac, MacInfo *macinfo, unsigned char *data, int data_len)
{
    if (!des_mac) {
        printf("des_mac为空\n");
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    if (!macinfo) {
        printf("macinfo为空\n");
        ERROR(ERR_PTR_NULL);
        return -1;
    }
    struct sockaddr_ll send_addr;
    memset(&send_addr, 0, sizeof(send_addr));
    send_addr.sll_family = AF_PACKET;
    send_addr.sll_ifindex = macinfo->id;
    send_addr.sll_protocol = htons(ETH_P_IP);
    send_addr.sll_hatype = 0;
    send_addr.sll_pkttype = 0;
    send_addr.sll_halen = ETH_ALEN;
    memcpy(send_addr.sll_addr, des_mac, ETH_ALEN);
    int send_len = sendto(macinfo->fd, data, data_len, 0, (struct sockaddr *)&send_addr, sizeof(send_addr));
#if TEST_DEBUG
    printf("发送IP包,发送长度:%d\n", send_len);
    printf("\n");
#endif
    return send_len;
}

int Route_SendARPMsg(Route *route, unsigned char *des_mac, MacInfo *macinfo, unsigned char *data, int data_len)
{
    struct sockaddr_ll send_addr;
    memset(&send_addr, 0, sizeof(send_addr));
    send_addr.sll_family = AF_PACKET;
    send_addr.sll_ifindex = macinfo->id;
    send_addr.sll_protocol = htons(ETH_P_ARP);
    send_addr.sll_hatype = 0;
    send_addr.sll_pkttype = 0;
    send_addr.sll_halen = ETH_ALEN;
    memcpy(send_addr.sll_addr, des_mac, ETH_ALEN);
    int send_len = sendto(macinfo->fd, data, data_len, 0, (struct sockaddr *)&send_addr, sizeof(send_addr));
    return send_len;
}

void Route_Close(Route **route)
{
    if (!route || !*route) {
        ERROR(ERR_PTR_NULL);
        return;
    }
    for (int i = 0; i < (*route)->iface_count; i++) {
        if ((*route)->infos[i].fd != -1) {
            close((*route)->infos[i].fd);
            (*route)->infos[i].fd = -1;
        }
    }
    if ((*route)->epoll_fd != -1) {
        close((*route)->epoll_fd);
        (*route)->epoll_fd = -1;
    }
    free(*route);
    *route = NULL;
}
