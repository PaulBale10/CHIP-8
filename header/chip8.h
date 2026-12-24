#ifndef CHIP8_CHIP8_H
#define CHIP8_CHIP8_H

#include <SDL2/SDL.h>
#include <stdint.h>

typedef uint8_t byte;
typedef uint16_t addr16_t;
typedef uint16_t stmt16_t;

#define BYTES_IN_CHAR_SPRITE 5
#define BYTES_ADDR16_T 2
#define BITS_IN_BYTE 8
#define BITS_IN_NIBBLE 4

#define CHIP8_SCREEN_WIDTH 64
#define CHIP8_SCREEN_HEIGHT 32
#define CHIP8_SCREEN_SIZE CHIP8_SCREEN_WIDTH*CHIP8_SCREEN_HEIGHT
#define CHIP8_REFRESH_HZ 60
#define CHIP8_KEY_NONE 255
#define CHIP8_MEMORY_SIZE 4096
#define CHIP8_STACK_SIZE 32
#define CHIP8_REGISTERS_NUM 16
#define CHIP8_KEYS_NUM 16
#define CHIP8_COSMACVIP_CONFIG 0
#define CHIP8_NONCOSMACVIP_CONFIG 1

#define SCREEN_SCALE 10
#define SCREEN_LENGTH CHIP8_SCREEN_WIDTH*SCREEN_SCALE
#define SCREEN_HEIGHT CHIP8_SCREEN_HEIGHT*SCREEN_SCALE
#define SCREEN_SIZE CHIP8_SCREEN_SIZE*SCREEN_SCALE

extern const byte FONT[CHIP8_KEYS_NUM * BYTES_IN_CHAR_SPRITE];

typedef struct {
    bool screen[CHIP8_SCREEN_SIZE];
    byte memory[CHIP8_MEMORY_SIZE];
    uint16_t clockRate;
    byte registerFile[CHIP8_REGISTERS_NUM];
    byte delayTimer;
    byte soundTimer;
    addr16_t stackPointer;
    addr16_t pc;
    addr16_t indexRegister;
} Chip8;


byte chip8_map_keypad(SDL_Scancode key);
void chip8_init(Chip8* interpreter);
void chip8_loadFontInMemory(Chip8* interpreter);
stmt16_t chip8_fetch(Chip8* interpreter);
void chip8_decodeAndExecute(Chip8* interpreter, stmt16_t statement, bool* keysRegistered, bool* keysPressed);
void chip8_initTimers(Chip8* interpreter, double* timerAccumulator);
void chip8_updateTimers(Chip8* interpreter, double* timerAccumulator, double dt_seconds);

#endif