CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Werror -Iinclude

TARGET := taskboard
SRCS := src/main.c src/storage.c src/workflow.c src/view.c
OBJS := $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

src/%.o: src/%.c include/board.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean