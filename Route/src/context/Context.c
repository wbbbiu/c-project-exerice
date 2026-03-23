#include"context/Context.h"
RouteContext *CreateRouteContext(){
    RouteContext *context=(RouteContext*)malloc(sizeof(RouteContext));
    ArpHash_Init(&context->hash);
    Pending_Init(&context->pendings);
    RowSocket_Init(&context->rowsoc);
    BackList_Init(&context->list);
    return context;
}
void CloseRouteContext(RouteContext **context){
    if(context){
        ERROR(ERR_PTR_NULL);
        return ;
    }
    ArpHash_Store(&(*context)->hash);
    free(*context);
    *context=NULL;
}