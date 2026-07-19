#include "Context/Context.h"
RouteContext *CreateRouteContext(char *network)
{
    RouteContext *context = (RouteContext *)malloc(sizeof(RouteContext));
    ArpHash_Init(&context->hash);
    Pending_Init(&context->pendings);
    Route_Init(&context->route, network);
    BackList_Init(&context->list);
    BackList_Load(&context->list); // 启动时从 ./Config/BackList.txt 恢复
    NAT_init(&context->nat);
    ICMP_init(&context->icmp_hash);
    return context;
}
void CloseRouteContext(RouteContext **context)
{
    if (!context) {
        ERROR(ERR_PTR_NULL);
        return;
    }
    ArpHash_Store(&(*context)->hash);
    free(*context);
    *context = NULL;
}