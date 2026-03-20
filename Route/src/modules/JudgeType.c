#include"modules/JudgeType.h"
PacketType Row_Type_Judeg(RowSocket *soc,char *data){
  if(!soc||!data){
    ERROR(ERR_PTR_NULL);
    return ERR;
  }
      unsigned short now_type;
      memcpy(&now_type,data+12,2);
      now_type=ntohs(now_type);
      if(now_type==0x800){
        return IP;
      }
      if(now_type==0x806){
        unsigned short Arp_Type;
        memcpy(&Arp_Type,data+20,2);
        Arp_Type=ntohs(Arp_Type);
        if(Arp_Type==1){
            return ARP_Request;
        }else{
            return ARP_Response;
        }
      }
      return ERR;
}