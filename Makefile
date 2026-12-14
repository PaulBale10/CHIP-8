CC      = gcc
CFLAGS  = -Wall -Wextra $(shell pkg-config --cflags sdl2)
LDFLAGS = $(shell pkg-config --libs sdl2)
TARGET  = build/main

all: $(TARGET)

$(TARGET): src/main.c
	mkdir -p $(dir $(TARGET))
	$(CC) -o $@ $< $(CFLAGS) $(LDFLAGS)