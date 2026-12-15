CC      = gcc
CFLAGS  = -Wall -Wextra $(shell pkg-config --cflags sdl2)
LDFLAGS = $(shell pkg-config --libs sdl2)
TARGET  = build/main
SRCS = src/main.c src/chip8.c

all: $(TARGET)

$(TARGET): $(SRCS)
	mkdir -p $(dir $(TARGET))
	$(CC) -o $@ $^ $(CFLAGS) $(LDFLAGS)