#include"context/Context.h"
RouteContext *CreateRouteContext(){
    RouteContext *context=(RouteContext*)malloc(sizeof(RouteContext));
    ArpHash_Init(&context->hash);
    Pending_Init(&context->pendings);
    RowSocket_Init(&context->rowsoc);
    return context;
}
void CloseRouteContext(RouteContext **context){
    if(context){
        ERROR(ERR_PTR_NULL);
        return ;
    }
    free(*context);
    *context=NULL;
}