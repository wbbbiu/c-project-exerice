#ifndef MEMPOOL_PORT_H
#define MEMPOOL_PORT_H

#include<pthread.h>
/*此处可以更改中断关闭方格式如下
#define MEMPOOL_ENTER_CRITICAL() 关闭中断函数调用
#define MEMPOOL_ENTER_CRITICAL() __disable_irq()
#define MEMPOOL_ENTER_CRITICAL() 启用中断函数调用
#define MEMPOOL_ENTER_CRITICAL() __enable_irq()
注意如果
用户使用 pthread，在某个 .c（比如 main.c）中定义：
  pthread_mutex_t mempool_lock = PTHREAD_MUTEX_INITIALIZER;
*/

#include <pthread.h>
extern pthread_mutex_t mempool_mutex;
#ifndef MEMPOOL_ENTER_CRITICAL
#define MEMPOOL_ENTER_CRITICAL() pthread_mutex_lock(&mempool_mutex)
#endif
#ifndef MEMPOOL_EXIT_CRITICAL
#define MEMPOOL_EXIT_CRITICAL() pthread_mutex_unlock(&mempool_mutex)
#endif
#endif
