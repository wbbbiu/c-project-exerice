#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>
#include "MemoryPool.h"

#define BLOCK_NUM  32
#define TEST_ROUND 10000

typedef struct TestObj {
    int id;
    char buffer[32];
} TestObj;

static void basic_test(MemoryPool *pool)
{
    printf("== basic_test ==\n");

    void *arr[BLOCK_NUM];

    for (int i = 0; i < BLOCK_NUM; ++i) {
        arr[i] = pool->opt.alloc(pool);
        assert(arr[i] != NULL);
        memset(arr[i], 0xAA, sizeof(TestObj));
    }

    void *extra = pool->opt.alloc(pool);
    printf("extra alloc = %p (NULL if no expansion)\n", extra);

    for (int i = 0; i < BLOCK_NUM; ++i) {
        assert(pool->opt.free(pool, arr[i]) == 1);
    }

    printf("basic_test pass\n\n");
}

static void reuse_test(MemoryPool *pool)
{
    printf("== reuse_test ==\n");

    void *p1 = pool->opt.alloc(pool);
    void *p2 = pool->opt.alloc(pool);

    pool->opt.free(pool, p1);

    void *p3 = pool->opt.alloc(pool);

    printf("p1=%p p3=%p (LIFO expected same)\n", p1, p3);

    pool->opt.free(pool, p2);
    pool->opt.free(pool, p3);

    printf("reuse_test pass\n\n");
}

static void random_stress_test(MemoryPool *pool)
{
    printf("== random_stress_test ==\n");

    void *arr[BLOCK_NUM] = {0};
    int allocated = 0;

    srand((unsigned)time(NULL));

    for (int i = 0; i < TEST_ROUND; ++i) {

        int op = rand() % 2;

        if (op == 0) {
            if (allocated < BLOCK_NUM) {
                void *p = pool->opt.alloc(pool);
                if (p) {
                    arr[allocated++] = p;
                    memset(p, 0x55, sizeof(TestObj));
                }
            }
        } else {
            if (allocated > 0) {
                int idx = rand() % allocated;
                pool->opt.free(pool, arr[idx]);
                arr[idx] = arr[allocated - 1];
                allocated--;
            }
        }
    }

    for (int i = 0; i < allocated; ++i)
        pool->opt.free(pool, arr[i]);

    printf("random_stress_test pass\n\n");
}

static void double_free_test(MemoryPool *pool)
{
    printf("== double_free_test ==\n");

    void *p = pool->opt.alloc(pool);
    assert(p);

    pool->opt.free(pool, p);

    int ret = pool->opt.free(pool, p);

    printf("double free return = %d (should fail if you detect it)\n", ret);

    printf("double_free_test done\n\n");
}

int main()
{
    printf("Creating memory pool...\n");

    MemoryPool *pool = Create_MenoryPool(TestObj, BLOCK_NUM);
    assert(pool != NULL);

    basic_test(pool);
    reuse_test(pool);
    random_stress_test(pool);
    double_free_test(pool);

    printf("Destroying memory pool...\n");
    pool->opt.destory(&pool);

    printf("All tests finished.\n");
    return 0;
}