CC=gcc
CFLAGS=-I/root/mylib -g -Wall 
LDFLAGS=-lpthread
test: MemoryPool.o main.o
	$(CC) $(CFLAGS) MemoryPool.o main.o $(LDFLAGS) -o test
main.o: main.c 
	$(CC) $(CFLAGS)  -c main.c -o main.o
MemoryPool.o: MemoryPool.c 
	$(CC) $(CFLAGS) -c MemoryPool.c -o MemoryPool.o
clean:
	rm -rf *.o test
