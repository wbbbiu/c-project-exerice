CC=gcc
CFLAGS= -Iinclude -I/root/mylib -Wall -g -DTEST  -MMD -MP -fsanitize=address -fsanitize=undefined 
OBJS= build/main.o build/DebugTool.o
OBJS+= build/Context.o
OBJS+= build/ArpDeal.o build/JudgeType.o build/Transmit.o build/BackList.o build/NAT.o
OBJS+= build/RowSocket.o build/MacHash.o build/Pending.o build/Cmd.o
DEPS= $(OBJS:.o=.d)
test:$(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o test
build/main.o:src/main.c
	$(CC) $(CFLAGS) src/main.c -c -o build/main.o
build/Context.o:src/context/Context.c
	$(CC) $(CFLAGS) src/context/Context.c -c -o build/Context.o
build/JudgeType.o:src/modules/JudgeType.c
	$(CC) $(CFLAGS) src/modules/JudgeType.c -c -o build/JudgeType.o
build/ArpDeal.o:src/modules/ArpDeal.c
	$(CC) $(CFLAGS) src/modules/ArpDeal.c -c -o build/ArpDeal.o
build/Transmit.o:src/modules/Transmit.c
	$(CC) $(CFLAGS) src/modules/Transmit.c -c -o build/Transmit.o
build/Cmd.o:src/modules/Cmd.c
	$(CC) $(CFLAGS) src/modules/Cmd.c -c -o build/Cmd.o
build/RowSocket.o:src/base/RowSocket.c
	$(CC) $(CFLAGS) src/base/RowSocket.c -c -o build/RowSocket.o
build/MacHash.o:src/base/MacHash.c
	$(CC) $(CFLAGS) src/base/MacHash.c -c -o build/MacHash.o
build/Pending.o:src/base/Pending.c
	$(CC) $(CFLAGS) src/base/Pending.c -c -o build/Pending.o
build/DebugTool.o:src/DebugTool.c
	$(CC) $(CFLAGS) src/DebugTool.c -c -o build/DebugTool.o
build/BackList.o:src/base/BackList.c
	$(CC) $(CFLAGS) src/base/BackList.c -c -o build/BackList.o
build/NAT.o:src/base/NAT.c
	$(CC) $(CFLAGS) src/base/NAT.c -c -o build/NAT.o
-include $(DEPS)
clean:
	rm -rf build/*.o test

