CC = gcc 
CFLAGS = -Wall -Wextra -O2 -I/local/courses/csse2310/include -L/local/courses/csse2310/lib -ltinyexpr -lm

TARGET = uqexpr

all: $(TARGET)
$(TARGET): uqexpr.c
	$(CC) $(CFLAGS) -o $(TARGET) uqexpr.c

Debug:
	 $(CC) $(CFLAGS) -fprofile-arcs -ftest-coverage -o uqexpr uqexpr.c

clean:
	rm -f $(TARGET)

.PHONY: all clean

