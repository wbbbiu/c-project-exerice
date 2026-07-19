#include "Func/JudgeType.h"
PacketType Row_Type_Judeg(Route *route, BackList *list, unsigned char *data, int recv_len)
{
    if (!route || !data) {
        ERROR(ERR_PTR_NULL);
        return ERR;
    }
    unsigned short now_type;
    if (recv_len < 14) {
        return ERR;
    }
    memcpy(&now_type, data + 12, 2);
    now_type = ntohs(now_type);
    if (now_type == 0x800) {
        uint32_t ip;
        if (recv_len < 34) {
            return ERR;
        }
        memcpy(&ip, data + 30, 4);
        int ret = BackList_Query(list, ip);
        if (ret) {
            return ERR;
        }
        return IP;
    }
    if (now_type == 0x806) {
        uint32_t ip;
        memcpy(&ip, data + 28, 4);
        int ret = BackList_Query(list, ip);
        if (ret) {
            return ERR;
        }
        unsigned short Arp_Type;
        memcpy(&Arp_Type, data + 20, 2);
        Arp_Type = ntohs(Arp_Type);
        if (Arp_Type == 1) {
            return ARP_Request;
        } else {
            return ARP_Response;
        }
    }
    return ERR;
}