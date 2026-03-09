#ifndef MEMPOOL_DEFAULT_CONFIG_H
#define MEMPOOL_DEFAULT_CONFIG_H
//canary模式检查向后越界为0关闭
#ifndef MEMPOOL_ISR_SAFE
#define MEMPOOL_ISR_SAFE 1
#endif
#ifndef MEMPOOL_CANARY
#define MEMPOOL_CANARY 1
#endif
//magic模式检查向前越界和这个野指针释放为0关闭
#ifndef MEMPOOL_MAGIC
#define MEMPOOL_MAGIC 1
#endif
//free模式检查double free为0关闭
#ifndef MEMPOOL_CHECK_FREE
#define MEMPOOL_CHECK_FREE 1
#endif
//观察者模式可以观察内存池使用情况并且调整
#ifndef OBSERVER_MODE
#define OBSERVER_MODE 1
#endif
#define MAGIC 0xDEADC0DE
#define CANARY 0xCAFEBABE

#ifndef MEMPOOL_ENTER_CRITICAL
#define MEMPOOL_ENTER_CRITICAL()
#endif
#ifndef MEMPOOL_EXIT_CRITICAL
#define MEMPOOL_EXIT_CRITICAL()
#endif

#endif