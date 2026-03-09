CC = gcc
# 基础标志：包含头文件路径、调试信息、警告
BASE_CFLAGS = -I/root/mylib -g -Wall -DTEST
# 基础链接库
BASE_LDFLAGS = -lpthread

# AddressSanitizer 专用标志
# -fsanitize=address: 开启内存错误检测
# -fno-omit-frame-pointer: 优化堆栈回溯（ASan 推荐）
ASAN_FLAGS = -fsanitize=address -fno-omit-frame-pointer

# ---------------------------------------------------------
# 目标 1: 普通版本 test
# ---------------------------------------------------------
# 使用基础标志
CFLAGS = $(BASE_CFLAGS)
LDFLAGS = $(BASE_LDFLAGS)

test: MemoryPool.o main.o
	$(CC) $(CFLAGS) MemoryPool.o main.o $(LDFLAGS) -o test

# ---------------------------------------------------------
# 目标 2: 带 ASAN 的版本 test_asan (或 testdebug)
# ---------------------------------------------------------
# 将 ASAN 标志追加到 CFLAGS 和 LDFLAGS 中
# 注意：ASAN 必须在编译和链接时都加上
test_asan: CFLAGS = $(BASE_CFLAGS) $(ASAN_FLAGS)
test_asan: LDFLAGS = $(BASE_LDFLAGS) $(ASAN_FLAGS)
test_asan: MemoryPool_asan.o main_asan.o
	$(CC) $(CFLAGS) MemoryPool_asan.o main_asan.o $(LDFLAGS) -o test_asan

# 为 ASAN 版本编译单独的目标文件 (避免对象文件污染)
# 这里利用 Make 的特定目标变量特性，或者显式写出规则
main_asan.o: main.c
	$(CC) $(BASE_CFLAGS) $(ASAN_FLAGS) -c main.c -o main_asan.o

MemoryPool_asan.o: MemoryPool.c
	$(CC) $(BASE_CFLAGS) $(ASAN_FLAGS) -c MemoryPool.c -o MemoryPool_asan.o

# ---------------------------------------------------------
# 通用规则 (用于普通版本的 .o 文件)
# ---------------------------------------------------------
main.o: main.c 
	$(CC) $(BASE_CFLAGS) -c main.c -o main.o

MemoryPool.o: MemoryPool.c 
	$(CC) $(BASE_CFLAGS) -c MemoryPool.c -o MemoryPool.o

# ---------------------------------------------------------
# 清理
# ---------------------------------------------------------
clean:
	rm -rf *.o test test_asan

# 为了方便，可以设置默认目标
.PHONY: all clean
all: test test_asan