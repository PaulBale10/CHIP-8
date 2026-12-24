#include "../header/chip8.h"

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

void chip8_init(Chip8 *interpreter) {
    memset(interpreter, 0, sizeof(*interpreter));
    interpreter->stackPointer = CHIP8_MEMORY_SIZE;
    interpreter->pc = 0x0200;
    interpreter->clockRate = 700;
}

byte chip8_map_keypad(SDL_Scancode key) {
    byte keyMapped;

    /*switch(key) {
        case SDL_SCANCODE_1:
            keyMapped = 1;
            break;
        case SDL_SCANCODE_2:
            keyMapped = 2;
            break;
        case SDL_SCANCODE_3:
            keyMapped = 3;
            break;
        case SDL_SCANCODE_4:
            keyMapped = 0xC;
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
            keyMapped = 0xD;
            break;
        case SDL_SCANCODE_A:
            keyMapped = 7;
            break;
        case SDL_SCANCODE_S:
            keyMapped = 8;
            break;
        case SDL_SCANCODE_D:
            keyMapped = 9;
            break;
        case SDL_SCANCODE_F:
            keyMapped = 0xE;
            break;
        case SDL_SCANCODE_Z:
            keyMapped = 0xA;
            break;
        case SDL_SCANCODE_X:
            keyMapped = 0;
            break;
        case SDL_SCANCODE_C:
            keyMapped = 0xB;
            break;
        case SDL_SCANCODE_V:
            keyMapped = 0xF;
            break;
        default:
            keyMapped = CHIP8_KEY_NONE;
            break;
    }*/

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


stmt16_t chip8_fetch(Chip8* interpreter) {
    if(interpreter->pc > 0xFFE) {
        interpreter->pc = 0x200;
    }

    stmt16_t statement = (interpreter->memory[interpreter->pc] << 8) \
        | interpreter->memory[interpreter->pc+1];
    interpreter->pc += 2;

    return statement;
}

void chip8_decodeAndExecute(Chip8* interpreter, stmt16_t statement, bool* keysRegistered, bool* keysPressed) {
    addr16_t poppedValue;
    uint16_t immediate;
    uint8_t randomNumber;
    byte carry;
    byte sum;
    byte subtraction;
    byte key;

    byte n0 = statement & 0x0F;                    // bit 3..0
    byte n1 = (statement >> 4) & 0x0F;             // bit 7..4
    byte n2 = (statement >> 8) & 0x0F;             // bit 11..8
    byte statementType = (statement >> 12) & 0x0F; // bit 15..12

    switch(statementType) {
        case 0x0: {
            switch(statement & 0x0FFF) {
                case 0x0E0: {
                    for(int i = 0; i < CHIP8_SCREEN_SIZE; i++) {
                        interpreter->screen[i] = false;
                    }
                    break;
                } case 0x0EE: {
                    poppedValue = (addr16_t)interpreter->memory[interpreter->stackPointer] << 8;
                    poppedValue |= interpreter->memory[(interpreter->stackPointer)+1];

                    interpreter->pc = poppedValue;
                    interpreter->stackPointer += BYTES_ADDR16_T;
                    break;
                }
            }
            break;
        } case 0x1: {
            immediate = statement & 0x0FFF;
            interpreter->pc = immediate;
            break;
        } case 0x2: {
            interpreter->stackPointer -= BYTES_ADDR16_T;
            interpreter->memory[interpreter->stackPointer] = ((interpreter->pc) >> 8) & 0xFF;
            interpreter->memory[(interpreter->stackPointer)+1] = (interpreter->pc) & 0xFF;

            immediate = statement & 0x0FFF;
            interpreter->pc = immediate;
            break;
        } case 0x3: {
            immediate = (n1 << 4) | n0;
            if(interpreter->registerFile[n2] == immediate)
                interpreter->pc += 2;
            break;
        } case 0x4: {
            immediate = (n1 << 4) | n0;
            if(interpreter->registerFile[n2] != immediate)
                interpreter->pc += 2;
            break;
        } case 0x5: {
            switch(n0) {
                case 0x0: {
                    if(interpreter->registerFile[n2] == interpreter->registerFile[n1])
                        interpreter->pc += 2;
                    break;
                }
            }
            break;
        } case 0x6: {
            interpreter->registerFile[n2] = (n1 << 4) | n0;
            break;
        } case 0x7: {
            interpreter->registerFile[n2] += (n1 << 4) | n0;
            break;
        } case 0x8:  {
            switch(n0) {
                case 0x0: {
                    interpreter->registerFile[n2] = interpreter->registerFile[n1];
                    break;
                } case 0x1: {
                    interpreter->registerFile[n2] |= interpreter->registerFile[n1];
                    break;
                } case 0x2: {
                    interpreter->registerFile[n2] &= interpreter->registerFile[n1];
                    break;
                } case 0x3: {
                    interpreter->registerFile[n2] ^= interpreter->registerFile[n1];
                    break;
                } case 0x4: {
                    sum = interpreter->registerFile[n2] + interpreter->registerFile[n1];
                    carry = (sum < interpreter->registerFile[n2]) ? 1 : 0;
                    
                    interpreter->registerFile[n2] = sum;
                    interpreter->registerFile[0xF] = carry;
                    break;
                } case 0x5: {
                    carry = (interpreter->registerFile[n2] >= interpreter->registerFile[n1]) ? 1 : 0;
                    subtraction = interpreter->registerFile[n2] - interpreter->registerFile[n1];

                    interpreter->registerFile[0xF] = carry;
                    interpreter->registerFile[n2] = subtraction;
                    break;
                } case 0x6: {
                    interpreter->registerFile[n2] = interpreter->registerFile[n1];

                    interpreter->registerFile[0xF] = interpreter->registerFile[n2] & 0x01;
                    interpreter->registerFile[n2] >>= 1;
                    break;
                } case 0x7: {
                    carry = (interpreter->registerFile[n1] >= interpreter->registerFile[n2]) ? 1 : 0;
                    subtraction = interpreter->registerFile[n1] - interpreter->registerFile[n2];

                    interpreter->registerFile[15] = carry;
                    interpreter->registerFile[n2] = subtraction;
                    break;
                } case 0xE: {
                    interpreter->registerFile[n2] = interpreter->registerFile[n1];

                    interpreter->registerFile[0xF] = interpreter->registerFile[n2] >> 7;
                    interpreter->registerFile[n2] <<= 1;
                    break;
                }
            }
            break;
        } case 0x9: {
            switch(n0) {
                case 0x0: {
                    if(interpreter->registerFile[n2] != interpreter->registerFile[n1])
                        interpreter->pc += 2;
                    break;
                }
            }
            break;
        } case 0xA: {
            immediate = statement & 0x0FFF;
            interpreter->indexRegister = immediate;
            break;
        } case 0xB: {
            immediate = statement & 0x0FFF;
            interpreter->pc = immediate + interpreter->registerFile[0];
            break;
        } case 0xC: {
            immediate = (n1 << 4) | n0;
            randomNumber = rand();

            interpreter->registerFile[n2] = randomNumber & immediate;
            break;
        } case 0xD: {
            uint8_t bit;
            uint8_t byteOfCharSprite;
            uint8_t x;
            uint8_t y = interpreter->registerFile[n1] % CHIP8_SCREEN_HEIGHT;
            uint8_t startX = interpreter->registerFile[n2] % CHIP8_SCREEN_WIDTH;
            interpreter->registerFile[15] = 0;

            for(int i = 0; i < n0; i++, y++) {
                x = startX;
                byteOfCharSprite = interpreter->memory[interpreter->indexRegister+i];
                for(int j = 0; j < BITS_IN_BYTE; j++, x++) {
                    bit = (byteOfCharSprite >> ((BITS_IN_BYTE - 1) - j)) & 1;
                    if(!interpreter->screen[y*CHIP8_SCREEN_WIDTH + x] && bit) {
                        interpreter->screen[y*CHIP8_SCREEN_WIDTH + x] = true;
                    } else if(interpreter->screen[y*CHIP8_SCREEN_WIDTH + x] && bit) {
                        interpreter->screen[y*CHIP8_SCREEN_WIDTH + x] = false;
                        interpreter->registerFile[15] = 1;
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
            }
            break;
        } case 0xF: {
            switch(statement & 0x00FF) {
                case 0x07: {
                    interpreter->registerFile[n2] = interpreter->delayTimer;
                    break;
                } case 0x15: {
                    interpreter->delayTimer = interpreter->registerFile[n2];
                    break;
                } case 0x18: {
                    interpreter->soundTimer = interpreter->registerFile[n2];
                    break;
                } case 0x1E: {
                    interpreter->indexRegister += interpreter->registerFile[n2];
                    break;
                } case 0x0A: {
                    bool thereIsKeyRegistered = false;
                    for(int i=0;i<16;i++) {
                        if(keysRegistered[i]) {
                            interpreter->registerFile[n2] = i;
                            thereIsKeyRegistered = true;
                            break;
                        }
                    }
                    if(!thereIsKeyRegistered) {
                        interpreter->pc -= 2;
                    }
                    break;
                } case 0x29: {
                    byte character = interpreter->registerFile[n2] & 0x0F;
                    interpreter->indexRegister = 0x050 + character*BYTES_IN_CHAR_SPRITE;
                    break;
                } case 0x33: {
                    int digits[3] = {
                        interpreter->registerFile[n2] / 100 % 10,
                        interpreter->registerFile[n2] / 10 % 10,
                        interpreter->registerFile[n2] % 10
                    };
                    for(int i = 0; i < 3; i++) {
                        interpreter->memory[interpreter->indexRegister+i] = digits[i];
                    }
                    break;
                } case 0x55: {
                    int numOfRegistersToStore = n2 + 1;
                    for(int i = 0; i < numOfRegistersToStore; i++) {
                        interpreter->memory[interpreter->indexRegister+i] = interpreter->registerFile[i]; 
                    }
                    break;
                } case 0x65: {
                    int numOfRegistersToLoad = n2 + 1;
                    for(int i = 0; i < numOfRegistersToLoad; i++) {
                        interpreter->registerFile[i] = interpreter->memory[interpreter->indexRegister+i];
                    }
                    break;
                }
            }
            break;
        }
    }
}

void chip8_updateTimers(Chip8* interpreter, double* timerAccumulator, double dt_seconds) {
    const double tick_period = 1.0 / (double)CHIP8_REFRESH_HZ;

    *timerAccumulator += dt_seconds;

    while(*timerAccumulator >= tick_period) {
        *timerAccumulator -= tick_period;

        if(interpreter->delayTimer > 0) {
            --interpreter->delayTimer;
        }
        if(interpreter->soundTimer > 0) {
            --interpreter->soundTimer;
        }
    }
}