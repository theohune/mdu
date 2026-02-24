CC = gcc
CFLAGS = -std=gnu11 -Werror -Wall -Wextra -Wpedantic -Wmissing-declarations -Wmissing-prototypes -Wold-style-definition

SRCS = mdu.c queue.c
OBJS = $(SRCS:.c=.o)
DEPS = mdu.h queue.h
TARGET = mdu

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -lm -pthread $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c $(DEPS)
	$(CC) -g $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all clean

