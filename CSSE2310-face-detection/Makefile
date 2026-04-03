#testing the svn connection
#REF: chatGPT help me recode this one
#start the Makefile
CC = gcc
CFLAGS=-Wall -Wextra -pedantic -std=gnu99
OPENCV_LIBS=-L/usr/lib64 -lopencv_core -lopencv_imgcodecs -lopencv_objdetect -lopencv_imgproc
PTHREAD_LIBS=-lpthread

all : uqfaceclient uqfacedetect

#client program
uqfaceclient: uqfaceclient.o protocol.o
	$(CC) $(CFLAGS) uqfaceclient.o protocol.o -o uqfaceclient

uqfaceclient.o: uqfaceclient.c
	$(CC) $(CFLAGS) -c uqfaceclient.c -o uqfaceclient.o

#server program
uqfacedetect: uqfacedetect.o protocol.o
	$(CC) $(CFLAGS) uqfacedetect.o protocol.o -o uqfacedetect $(OPENCV_LIBS) $(PTHREAD_LIBS)

uqfacedetect.o: uqfacedetect.c
	$(CC) $(CFLAGS) -c uqfacedetect.c -o uqfacedetect.o

#protocol share lib
protocol.o: protocol.c protocol.h
	$(CC) $(CFLAGS) -c protocol.c -o protocol.o

#clean file
clean:
	rm -f *.o uqfacedetect

.PHONY: all clean
