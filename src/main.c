#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>

typedef uint8_t byte;
typedef uint16_t addr16_t;
typedef uint16_t stmt16_t;

byte map_keypad(SDL_Scancode key);
stmt16_t fetch(const byte* memory, addr16_t* pc);
void decodeAndExecute(byte* delayTimer, byte* soundTimer, bool* areKeysPressed, addr16_t* stackPointer, byte* memory, bool* screen, stmt16_t statement, byte* registerFile, addr16_t* pc, addr16_t* indexRegister);
double getNow();
void initTimers(byte* delayTimer, byte* soundTimer, double* timerAccumulator);
void updateTimers(byte* delayTimer, byte* soundTimer, double* timerAccumulator, double dt_seconds);

#define BYTES_ADDR16_T 2
#define BITS_IN_BYTE 8
#define BITS_IN_NIBBLE 4

#define CHIP8_SCREEN_WIDTH 64
#define CHIP8_SCREEN_HEIGHT 32
#define CHIP8_SCREEN_SIZE CHIP8_SCREEN_WIDTH*CHIP8_SCREEN_HEIGHT
#define SCREEN_SCALE 10
#define SCREEN_LENGTH CHIP8_SCREEN_WIDTH*SCREEN_SCALE
#define SCREEN_HEIGHT CHIP8_SCREEN_HEIGHT*SCREEN_SCALE
#define SCREEN_SIZE CHIP8_SCREEN_SIZE*SCREEN_SCALE
#define MEMORY_SIZE 4096
#define STACK_SIZE 32
#define REGISTERS_NUM 16
#define KEYS_NUM 16
#define BYTES_PER_CHAR_SPRITE 5
#define CHIP8_KEY_NONE 255

int main() {
    const byte FONT[KEYS_NUM*BYTES_PER_CHAR_SPRITE] = {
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
    
    bool screen[CHIP8_SCREEN_SIZE] = {0};
    byte memory[MEMORY_SIZE] = {0};
    byte registerFile[REGISTERS_NUM] = {0};
    byte delayTimer;
    byte soundTimer;
    double timerAccumulator;
    double previousTime = getNow();
    double currentTime;
    double dt;
    stmt16_t statement;
    addr16_t stackPointer = MEMORY_SIZE;
    addr16_t pc = 0x0200;
    addr16_t indexRegister;

    byte key;
    bool areKeysPressed[KEYS_NUM] = {
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 0, 0
    };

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
    fread(&memory[0x0200], 1, MEMORY_SIZE - 0x0200, fp);
    fclose(fp);

    for (int i = 0x0050; i < 0x0050 + KEYS_NUM * BYTES_PER_CHAR_SPRITE; i++) {
        memory[i] = FONT[i-0x0050];
    }
    
    srand((unsigned int)time(NULL));
    initTimers(&delayTimer, &soundTimer, &timerAccumulator);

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
        while (SDL_PollEvent(&event)) {
            if(event.type == SDL_QUIT) {
                run = false;
            }
            if(event.type == SDL_KEYDOWN) {
                if(event.key.keysym.sym == SDLK_ESCAPE) {
                    run = false;
                } else {
                    key = map_keypad(event.key.keysym.scancode);
                    if(key != CHIP8_KEY_NONE) areKeysPressed[key] = true;
                }
            } else if(event.type == SDL_KEYUP) {
                key = map_keypad(event.key.keysym.scancode);
                if(key != CHIP8_KEY_NONE) areKeysPressed[key] = false;
            }
        }

        currentTime = getNow();
        dt = currentTime - previousTime;
        previousTime = currentTime;

        updateTimers(&delayTimer, &soundTimer, &timerAccumulator, dt);

        statement = fetch(memory, &pc);
        decodeAndExecute(&delayTimer, &soundTimer, areKeysPressed, &stackPointer, memory, screen, statement, registerFile, &pc, &indexRegister);
        
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);

        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);

        for(int y = 0; y < CHIP8_SCREEN_HEIGHT; y++) {
            for(int x = 0; x < CHIP8_SCREEN_WIDTH; x++) {
                if(screen[y * CHIP8_SCREEN_WIDTH + x]) {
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


byte map_keypad(SDL_Scancode key) {
    byte keyMapped;

    switch(key) {
        case SDL_SCANCODE_1:
            keyMapped = 0;
            break;
        case SDL_SCANCODE_2:
            keyMapped = 1;
            break;
        case SDL_SCANCODE_3:
            keyMapped = 2;
            break;
        case SDL_SCANCODE_4:
            keyMapped = 3;
            break;
        case SDL_SCANCODE_Q:
            keyMapped = 4;
            break;
        case SDL_SCANCODE_W:
            keyMapped = 5;
            break;
        case SDL_SCANCODE_E:
            keyMapped = 6;
            break;
        case SDL_SCANCODE_R:
            keyMapped = 7;
            break;
        case SDL_SCANCODE_A:
            keyMapped = 8;
            break;
        case SDL_SCANCODE_S:
            keyMapped = 9;
            break;
        case SDL_SCANCODE_D:
            keyMapped = 10;
            break;
        case SDL_SCANCODE_F:
            keyMapped = 11;
            break;
        case SDL_SCANCODE_Z:
            keyMapped = 12;
            break;
        case SDL_SCANCODE_X:
            keyMapped = 13;
            break;
        case SDL_SCANCODE_C:
            keyMapped = 14;
            break;
        case SDL_SCANCODE_V:
            keyMapped = 15;
            break;
        default:
            keyMapped = CHIP8_KEY_NONE;
            break;
    }

    return keyMapped;
}


stmt16_t fetch(const byte* memory, addr16_t* pc) {
    if(*pc > 0xFFE) {
        *pc = 0x200;
    }

    stmt16_t statement = (memory[*pc] << 8) | memory[*pc+1];
    *pc += 2;

    return statement;
}

void decodeAndExecute(byte* delayTimer, byte* soundTimer, bool* areKeysPressed, addr16_t* stackPointer, byte* memory, bool* screen, stmt16_t statement, byte* registerFile, addr16_t* pc, addr16_t* indexRegister) {
    addr16_t poppedValue;
    uint16_t immediate;
    uint8_t randomNumber;
    byte carry;
    byte sum;
    byte subtraction;
    byte key = CHIP8_KEY_NONE;

    byte n0 = statement & 0x0F;                    // bit 3..0
    byte n1 = (statement >> 4) & 0x0F;             // bit 7..4
    byte n2 = (statement >> 8) & 0x0F;             // bit 11..8
    byte statementType = (statement >> 12) & 0x0F; // bit 15..12

    switch(statementType) {
        case 0x0: {
            switch(statement & 0x0FFF) {
                case 0x0E0: {
                    for(int i = 0; i < CHIP8_SCREEN_SIZE; i++) {
                        screen[i] = false;
                    }
                    break;
                } case 0x0EE: {
                    poppedValue = (addr16_t)memory[*stackPointer] << 8;
                    poppedValue |= memory[(*stackPointer)+1];

                    *pc = poppedValue;
                    *stackPointer += BYTES_ADDR16_T;
                    break;
                }
            }
            break;
        } case 0x1: {
            immediate = statement & 0x0FFF;
            *pc = immediate;
            break;
        } case 0x2: {
            *stackPointer -= BYTES_ADDR16_T;
            memory[*stackPointer] = ((*pc) >> 8) & 0xFF;
            memory[(*stackPointer)+1] = (*pc) & 0xFF;

            immediate = statement & 0x0FFF;
            *pc = immediate;
            break;
        } case 0x3: {
            immediate = (n1 << 4) | n0;
            if(registerFile[n2] == immediate)
                *pc += 2;
            break;
        } case 0x4: {
            immediate = (n1 << 4) | n0;
            if(registerFile[n2] != immediate)
                *pc += 2;
            break;
        } case 0x5: {
            switch(n0) {
                case 0x0: {
                    if(registerFile[n2] == registerFile[n1])
                        *pc += 2;
                    break;
                }
            }
            break;
        } case 0x6: {
            registerFile[n2] = (n1 << 4) | n0;
            break;
        } case 0x7: {
            registerFile[n2] += (n1 << 4) | n0;
            break;
        } case 0x8:  {
            switch(n0) {
                case 0x0: {
                    registerFile[n2] = registerFile[n1];
                    break;
                } case 0x1: {
                    registerFile[n2] |= registerFile[n1];
                    break;
                } case 0x2: {
                    registerFile[n2] &= registerFile[n1];
                    break;
                } case 0x3: {
                    registerFile[n2] ^= registerFile[n1];
                    break;
                } case 0x4: {
                    sum = registerFile[n2] + registerFile[n1];
                    carry = (sum < registerFile[n2]) ? 1 : 0;
                    
                    registerFile[n2] = sum;
                    registerFile[0xF] = carry;
                    break;
                } case 0x5: {
                    carry = (registerFile[n2] >= registerFile[n1]) ? 1 : 0;
                    subtraction = registerFile[n2] - registerFile[n1];

                    registerFile[0xF] = carry;
                    registerFile[n2] = subtraction;
                    break;
                } case 0x6: {
                    registerFile[n2] = registerFile[n1];

                    registerFile[0xF] = registerFile[n2] & 0x01;
                    registerFile[n2] >>= 1;
                    break;
                } case 0x7: {
                    carry = (registerFile[n1] >= registerFile[n2]) ? 1 : 0;
                    subtraction = registerFile[n1] - registerFile[n2];

                    registerFile[15] = carry;
                    registerFile[n2] = subtraction;
                    break;
                } case 0xE: {
                    registerFile[n2] = registerFile[n1];

                    registerFile[0xF] = registerFile[n2] >> 7;
                    registerFile[n2] <<= 1;
                    break;
                }
            }
            break;
        } case 0x9: {
            switch(n0) {
                case 0x0: {
                    if(registerFile[n2] != registerFile[n1])
                        *pc += 2;
                    break;
                }
            }
            break;
        } case 0xA: {
            immediate = statement & 0x0FFF;
            *indexRegister = immediate;
            break;
        } case 0xB: {
            immediate = statement & 0x0FFF;
            *pc = immediate + registerFile[0];
            break;
        } case 0xC: {
            immediate = (n1 << 4) | n0;
            randomNumber = rand();

            registerFile[n2] = randomNumber & immediate;
            break;
        } case 0xD: {
            uint8_t bit;
            uint8_t byteOfCharSprite;
            uint8_t x;
            uint8_t y = registerFile[n1] % CHIP8_SCREEN_HEIGHT;
            uint8_t startX = registerFile[n2] % CHIP8_SCREEN_WIDTH;
            registerFile[15] = 0;

            for(int i = 0; i < n0; i++, y++) {
                x = startX;
                byteOfCharSprite = memory[*indexRegister+i];
                for(int j = 0; j < BITS_IN_BYTE; j++, x++) {
                    bit = (byteOfCharSprite >> ((BITS_IN_BYTE - 1) - j)) & 1;
                    if(!screen[y*CHIP8_SCREEN_WIDTH + x] && bit) {
                        screen[y*CHIP8_SCREEN_WIDTH + x] = true;
                    } else if(screen[y*CHIP8_SCREEN_WIDTH + x] && bit) {
                        screen[y*CHIP8_SCREEN_WIDTH + x] = false;
                        registerFile[15] = 1;
                    }
                    if(x == 63) {
                        break;
                    }
                }
                if(y == 31) {
                    break;
                }
            }
            break;
        } case 0xE: {
            switch(statement & 0x00FF) {
                case 0x9E: {
                    key = registerFile[n2];
                    if(key < KEYS_NUM && areKeysPressed[key])
                        *pc += 2;
                    break;
                } case 0xA1: {
                    key = registerFile[n2];
                    if(key < KEYS_NUM && !areKeysPressed[key]) {
                        *pc += 2;
                    }
                    break;
                }
            }
            break;
        } case 0xF: {
            switch(statement & 0x00FF) {
                case 0x07: {
                    registerFile[n2] = *delayTimer;
                    break;
                } case 0x15: {
                    *delayTimer = registerFile[n2];
                    break;
                } case 0x18: {
                    *soundTimer = registerFile[n2];
                    break;
                } case 0x1E: {
                    *indexRegister += registerFile[n2];
                    break;
                } case 0x0A: {
                    for(int i = 0; i < KEYS_NUM; i++) {
                        if(areKeysPressed[i]) {
                            key = i;
                            break;
                        }
                    }

                    if(key == CHIP8_KEY_NONE) {
                        *pc -= 2;
                    } else {
                        registerFile[n2] = key;
                    }
                    break;
                } case 0x29: {
                    byte character = registerFile[n2] & 0x0F;
                    *indexRegister = 0x050 + character*BYTES_PER_CHAR_SPRITE;
                    break;
                } case 0x33: {
                    int digits[3] = {
                        registerFile[n2] / 100 % 10,
                        registerFile[n2] / 10 % 10,
                        registerFile[n2] % 10
                    };
                    for(int i = 0; i < 3; i++) {
                        memory[*indexRegister+i] = digits[i];
                    }
                    break;
                } case 0x55: {
                    int numOfRegistersToStore = n2 + 1;
                    for(int i = 0; i < numOfRegistersToStore; i++) {
                        memory[*indexRegister+i] = registerFile[i]; 
                    }
                    break;
                } case 0x65: {
                    int numOfRegistersToLoad = n2 + 1;
                    for(int i = 0; i < numOfRegistersToLoad; i++) {
                        registerFile[i] = memory[*indexRegister+i];
                    }
                    break;
                }
            }
            break;
        }
    }
}

double getNow() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

void initTimers(byte* delayTimer, byte* soundTimer, double* timerAccumulator) {
    *delayTimer = 0;
    *soundTimer = 0;
    *timerAccumulator = 0.0;
}

void updateTimers(byte* delayTimer, byte* soundTimer, double* timerAccumulator, double dt_seconds) {
    const double tick_period = 1.0 / 60.0; // ~0.0166667 s (60 Hz)

    *timerAccumulator += dt_seconds;

    while(*timerAccumulator >= tick_period) {
        *timerAccumulator -= tick_period;

        if(*delayTimer > 0) {
            --*delayTimer;
        }
        if(*soundTimer > 0) {
            --*soundTimer;
        }
    }
}