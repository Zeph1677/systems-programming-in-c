CC = gcc 
CFLAGS = -Wall -Wextra -pedantic -std=gnu99 -I/local/courses/csse2310/include
LDFLAGS = -L/local/courses/csse2310/lib -lcsse2310a3

TARGET = uqparallel

qparallel: uqparallel.o
	$(CC) $(CFLAGS) -o uqparallel uqparallel.o $(LDFLAGS)

uqparallel.o: uqparallel.c
	$(CC) $(CFLAGS) -c uqparallel.c

clean:
	rm -f $(TARGET) *.o

.PHONY: all clean
