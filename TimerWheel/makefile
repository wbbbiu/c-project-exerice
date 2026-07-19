CC=gcc
BASE_CFLAGS= -I/root/mylib -g -Wall -DTEST
BASE_LDFLAGS = -lpthread
ASAN_FLAGS = -fsanitize=address -fno-omit-frame-pointer
test: main.o TimerWheel.o
	$(CC) $(BASE_CFLAG) $(ASAN_FLAGS) main.o TimerWheel.o $(BASE_LDFLAGS) -o test
main.o: main.c 
	$(CC) $(BASE_CFLAGS) -c main.c -o main.o
TimerWheel.o: TimerWheel.c 
	$(CC) $(BASE_CFLAGS) -c TimerWheel.c -o TimerWheel.o
clean:
	rm -rf *.o test