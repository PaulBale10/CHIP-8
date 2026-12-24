/*
if(event.type == SDL_KEYDOWN) {
                if(event.key.keysym.sym == SDLK_ESCAPE) {
                    run = false;
                } else {
                    key = chip8_map_keypad(event.key.keysym.scancode);
                    if(key != CHIP8_KEY_NONE) keysPressed[key] = true;
                }
            } else if(event.type == SDL_KEYUP) {
                key = chip8_map_keypad(event.key.keysym.scancode);
                if(key != CHIP8_KEY_NONE) keysPressed[key] = false;
            }

case 0x9E: {
                    key = interpreter->registerFile[n2];
                    if(key < CHIP8_KEYS_NUM && keysPressed[key])
                        interpreter->pc += 2;
                    break;
                } case 0xA1: {
                    key = interpreter->registerFile[n2];
                    if(key < CHIP8_KEYS_NUM && !keysPressed[key]) {
                        interpreter->pc += 2;
                    }
                    break;
                }
*/

#include "../header/chip8.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

int initSDLContext(SDL_Window** window, SDL_Renderer** renderer);
void manageInput(SDL_Event* event, bool* run, byte* keyPressed, byte* keyRegistered);
double getNow();
void turnOffKeysRegisteredInPreviousLoop(bool* keysRegistered);

int main() {
    double timerAccumulator = 0.0;
    double previousTime = getNow();
    double currentTime;
    double dt;
    stmt16_t statement;
    byte key;
    bool thereAreKeysRegistered = false;
    bool keysPressed[16] = {false};
    bool keysRegistered[16] = {false};
    Chip8 interpreter; chip8_init(&interpreter);

    char inputName[100];
    char filePath[128];
    printf("Type the ROM you want to run (e.g., hello.ch8)\n");
    if(scanf("%99s", inputName) != 1) {
        fprintf(stderr, "Invalid input\n");
        return EXIT_FAILURE;
    }
    snprintf(filePath, sizeof(filePath), "rom/%s", inputName);
    
    FILE* fp = fopen(filePath, "rb");
    if(fp == NULL) {
        fprintf(stderr, "Error opening ROM: %s\n", filePath);
        return EXIT_FAILURE;
    }
    fread(&interpreter.memory[0x0200], 1, CHIP8_MEMORY_SIZE - 0x0200, fp);
    fclose(fp);

    SDL_Event event;
    SDL_Window* win;
    SDL_Renderer* ren;
    if(initSDLContext(&win, &ren) == EXIT_FAILURE) {
        return EXIT_FAILURE; 
    }
    
    bool run = true;
    while(run) {
        while(SDL_PollEvent(&event) || thereAreKeysRegistered) {
            turnOffKeysRegisteredInPreviousLoop(keysRegistered);

            if(event.type == SDL_QUIT) {
                run = false;
            }
            if(event.type == SDL_KEYDOWN) {
                if(event.key.keysym.sym == SDLK_ESCAPE) {
                    run = false;
                } else {
                    key = chip8_map_keypad(event.key.keysym.scancode);
                    if(key != CHIP8_KEY_NONE) keysPressed[key] = true;
                }
            } else if(event.type == SDL_KEYUP) {
                key = chip8_map_keypad(event.key.keysym.scancode);
                if(key != CHIP8_KEY_NONE) {
                    keysRegistered[key] = true;
                    keysPressed[key] = false;
                }
            }
        }

        currentTime = getNow();
        dt = currentTime - previousTime;
        previousTime = currentTime;

        chip8_updateTimers(&interpreter, &timerAccumulator, dt);

        for(int i = 0; i < interpreter.clockRate / 60; i++) {
            statement = chip8_fetch(&interpreter);
            chip8_decodeAndExecute(&interpreter, statement, keysRegistered, keysPressed);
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

int initSDLContext(SDL_Window** window, SDL_Renderer** renderer) {
    if(SDL_Init(SDL_INIT_EVERYTHING) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    SDL_StopTextInput();

    *window = SDL_CreateWindow("Hello World!", -1, -1, SCREEN_LENGTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if(*window == NULL) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    
    *renderer = SDL_CreateRenderer(*window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if(*renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(*window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

void manageInput(SDL_Event* event, bool* run, byte* keyPressed, byte* keyRegistered) {
    while(SDL_PollEvent(event)) {
        if(event->type == SDL_QUIT) {
            *run = false;
        } else if(event->type == SDL_KEYDOWN) {
            if(event->key.keysym.sym == SDLK_ESCAPE) {
                *run = false;
            } else {
                *keyPressed = chip8_map_keypad(event->key.keysym.scancode);
                *keyRegistered = CHIP8_KEY_NONE;
            }
        } else if(event->type == SDL_KEYUP) {
            *keyPressed = CHIP8_KEY_NONE;
            *keyRegistered = chip8_map_keypad(event->key.keysym.scancode);
        }
    }
}

double getNow() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

void turnOffKeysRegisteredInPreviousLoop(bool* keysRegistered) {
    for(int i=0;i<16;i++) {
        if(keysRegistered[i]) {
            keysRegistered[i] = false;
        }
    }
}