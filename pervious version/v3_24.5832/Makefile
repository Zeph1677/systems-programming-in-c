CC=gcc
CFLAGS=-Wall -Wextra -pedantic -std=gnu99
OPENCV_LIBS=-L/usr/lib64 -lopencv_core -lopencv_imgcodecs -lopencv_objdetect -lopencv_imgproc
PTHREAD_LIBS=-lpthread

# Default target builds both programs
all: uqfaceclient uqfacedetect

# Client program
uqfaceclient: uqfaceclient.o protocol.o
	$(CC) $(CFLAGS) -o uqfaceclient uqfaceclient.o protocol.o

uqfaceclient.o: uqfaceclient.c protocol.h
	$(CC) $(CFLAGS) -c uqfaceclient.c

# Server program  
uqfacedetect: uqfacedetect.o protocol.o
	$(CC) $(CFLAGS) -o uqfacedetect uqfacedetect.o protocol.o $(OPENCV_LIBS) $(PTHREAD_LIBS)

uqfacedetect.o: uqfacedetect.c protocol.h
	$(CC) $(CFLAGS) -c uqfacedetect.c

# Protocol shared library
protocol.o: protocol.c protocol.h
	$(CC) $(CFLAGS) -c protocol.c

# Clean build artifacts
clean:
	rm -f *.o uqfaceclient uqfacedetect

.PHONY: all clean