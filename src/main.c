#include "../header/chip8.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

double getNow();

int main() {
    const byte FONT[CHIP8_KEYS_NUM*BYTES_IN_CHAR_SPRITE] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };

    double timerAccumulator;
    double previousTime = getNow();
    double currentTime;
    double dt;
    stmt16_t statement;
    byte keyPressed = CHIP8_KEY_NONE;
    byte keyRegistered = CHIP8_KEY_NONE;
    Chip8 interpreter; chip8_init(&interpreter);

    char inputName[100];
    char filePath[128];
    printf("Type the ROM you want to run (e.g., hello.ch8)\n");
    if (scanf("%99s", inputName) != 1) {
        fprintf(stderr, "Invalid input\n");
        return EXIT_FAILURE;
    }
    snprintf(filePath, sizeof(filePath), "rom/%s", inputName);
    
    FILE *fp = fopen(filePath, "rb");
    if (fp == NULL) {
        fprintf(stderr, "Error opening ROM: %s\n", filePath);
        return EXIT_FAILURE;
    }
    fread(&interpreter.memory[0x0200], 1, CHIP8_MEMORY_SIZE - 0x0200, fp);
    fclose(fp);

    for (int i = 0x0050; i < 0x0050 + CHIP8_KEYS_NUM * BYTES_IN_CHAR_SPRITE; i++) {
        interpreter.memory[i] = FONT[i-0x0050];
    }
    
    srand((unsigned int)time(NULL));
    chip8_initTimers(&interpreter, &timerAccumulator);

    SDL_Event event;
    bool run = true;
    if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    SDL_Window* win = SDL_CreateWindow("Hello World!", -1, -1, SCREEN_LENGTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (win == NULL) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (ren == NULL) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return EXIT_FAILURE;
    }
    
    while(run) {
        while(SDL_PollEvent(&event)) {
            if(event.type == SDL_QUIT) {
                run = false;
            }
            if(event.type == SDL_KEYDOWN) {
                if(event.key.keysym.sym == SDLK_ESCAPE) {
                    run = false;
                } else {
                    keyPressed = chip8_map_keypad(event.key.keysym.scancode);
                    keyRegistered = CHIP8_KEY_NONE;
                }
            } else if(event.type == SDL_KEYUP) {
                keyPressed = CHIP8_KEY_NONE;
                keyRegistered = chip8_map_keypad(event.key.keysym.scancode);
            }
        }
        //printf("a che velocità vai?\n");
        currentTime = getNow();
        dt = currentTime - previousTime;
        previousTime = currentTime;

        chip8_updateTimers(&interpreter, &timerAccumulator, dt);

        for(int i = 0; i < interpreter.clockRate / 60; i++) {
            statement = chip8_fetch(&interpreter);
            chip8_decodeAndExecute(&interpreter, statement, &keyRegistered, keyPressed);
        }
        
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        for(int y = 0; y < CHIP8_SCREEN_HEIGHT; y++) {
            for(int x = 0; x < CHIP8_SCREEN_WIDTH; x++) {
                if(interpreter.screen[y * CHIP8_SCREEN_WIDTH + x]) {
                    SDL_Rect rect = {
                        x * SCREEN_SCALE,
                        y * SCREEN_SCALE,
                        SCREEN_SCALE,
                        SCREEN_SCALE
                    };
                    SDL_RenderFillRect(ren, &rect);
                }
            }
        }
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }
    
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    
    return EXIT_SUCCESS;
}

double getNow() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}