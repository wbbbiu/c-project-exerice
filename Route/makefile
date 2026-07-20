CC=gcc
CFLAGS= -Iinclude -I/root/mylib -Wall -g  -MMD -MP -fsanitize=address -fsanitize=undefined 
OBJS= build/main.o build/DebugTool.o
OBJS+= build/Context.o
OBJS+= build/ArpDeal.o build/JudgeType.o build/Transmit.o build/Packet_Modify.o build/ArpFunc.o build/BackList.o build/NAT.o build/ICMP.o
OBJS+= build/Route.o build/MacHash.o build/Pending.o build/Cmd.o build/Core_Handler.o
DEPS= $(OBJS:.o=.d)
test:$(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o test
build/main.o:src/main.c
	$(CC) $(CFLAGS) src/main.c -c -o build/main.o
build/Context.o:src/Context/Context.c
	$(CC) $(CFLAGS) src/Context/Context.c -c -o build/Context.o
build/JudgeType.o:src/Func/JudgeType.c
	$(CC) $(CFLAGS) src/Func/JudgeType.c -c -o build/JudgeType.o
build/Packet_Modify.o:src/Func/packet_modify.c
	$(CC) $(CFLAGS) src/Func/packet_modify.c -c -o build/Packet_Modify.o
build/ArpFunc.o:src/Func/ArpFunc.c
	$(CC) $(CFLAGS) src/Func/ArpFunc.c -c -o build/ArpFunc.o
build/ArpDeal.o:src/Modules/ArpDeal.c
	$(CC) $(CFLAGS) src/Modules/ArpDeal.c -c -o build/ArpDeal.o
build/Transmit.o:src/Modules/Transmit.c
	$(CC) $(CFLAGS) src/Modules/Transmit.c -c -o build/Transmit.o
build/Cmd.o:src/Modules/Cmd.c
	$(CC) $(CFLAGS) src/Modules/Cmd.c -c -o build/Cmd.o
build/Core_Handler.o:src/Controller/Core_Handler.c
	$(CC) $(CFLAGS) src/Controller/Core_Handler.c -c -o build/Core_Handler.o
build/Route.o:src/Base/Route.c
	$(CC) $(CFLAGS) src/Base/Route.c -c -o build/Route.o
build/MacHash.o:src/Base/MacHash.c
	$(CC) $(CFLAGS) src/Base/MacHash.c -c -o build/MacHash.o
build/Pending.o:src/Base/Pending.c
	$(CC) $(CFLAGS) src/Base/Pending.c -c -o build/Pending.o
build/DebugTool.o:src/DebugTool.c
	$(CC) $(CFLAGS) src/DebugTool.c -c -o build/DebugTool.o
build/BackList.o:src/Base/BackList.c
	$(CC) $(CFLAGS) src/Base/BackList.c -c -o build/BackList.o
build/NAT.o:src/Base/NAT.c
	$(CC) $(CFLAGS) src/Base/NAT.c -c -o build/NAT.o
build/ICMP.o:src/Base/ICMP.c
	$(CC) $(CFLAGS) src/Base/ICMP.c -c -o build/ICMP.o
-include $(DEPS)
clean:
	rm -rf build/*.o build/*.d test
