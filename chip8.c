#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

uint8_t chip8_fontset[80] =
{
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

struct Chip8 {
    uint16_t PC; // Program Counter, currently executing instruction
    uint16_t I; // Index register
    uint16_t SP; // Stack Pointer, points to the top of the stack

    uint16_t stack[16]; // Stack for storing return addresses
    uint16_t V[16]; // General purpose registers V0 to VF
    uint8_t memory[4096]; // Memory

    uint8_t delay_timer; // Delay timer
    uint8_t sound_timer; // Sound timer

    uint8_t keyboard[16]; // Key states
    uint8_t screen[64 * 32]; // Screen pixels, each byte represents 8 pixels
};

void init_chip8(struct Chip8 *chip8) {
    for (int i = 0; i < 4096; i++) {
        chip8->memory[i] = 0;
    }
    for (int i = 0; i < 80; i++) {
        chip8->memory[i] = chip8_fontset[i];
    }

    chip8->delay_timer = 0;
    chip8->sound_timer = 0;
    chip8->PC = 0x200; // Programs start at memory location 0x200
    chip8->I = 0;
    chip8->SP = 0;
}

void load_program(struct Chip8 *chip8, const char *filename) {
    FILE *file;

    fopen_s(&file, filename, "rb");
    if (file == NULL) {
        fprintf_s(stderr, "Could not open file: %s\n", filename);
        exit(EXIT_FAILURE);
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    fread(chip8->memory + 0x200, 1, file_size, file);
    fclose(file);
}

void key_down(struct Chip8 *chip8, uint8_t key) {
    chip8->keyboard[key] = 1;
}

void key_up(struct Chip8 *chip8, uint8_t key) {
    chip8->keyboard[key] = 0;
}

void update_timers(struct Chip8 *chip8) {
    if (chip8->delay_timer > 0) {
        chip8->delay_timer--;
    }
    if (chip8->sound_timer > 0) {
        chip8->sound_timer--;
    }
}

// Fetch the instruction at the program counter and increment the program counter by 2 (since each instruction is 2 bytes)
uint16_t fetch_instruction(struct Chip8 *chip8) {
    uint16_t instruction = (chip8->memory[chip8->PC] << 8) | chip8->memory[chip8->PC + 1];
    chip8->PC += 2;
    return instruction;
}

// Decode and execute the instruction
void execute(struct Chip8 *chip8, uint16_t instruction) {
    if (instruction == 0) {
        return; // No instruction to execute
    }

    uint16_t opcode = instruction & 0xF000; // Get the first 4 bits of the instruction
    uint16_t x = (instruction & 0x0F00) >> 8; // Get the second 4 bits (register X)
    uint16_t y = (instruction & 0x00F0) >> 4; // Get the third 4 bits (register Y)
    uint16_t n = instruction & 0x000F; // Get the last 4 bits (nibble)
    uint16_t nn = instruction & 0x00FF; // Get the last 8 bits (byte)
    uint16_t nnn = instruction & 0x0FFF; // Get the last 12 bits (address)

    printf("Instruction: 0x%04X\n", instruction);
    printf("Opcode: 0x%04X, x: %d, y: %d, n: %d, nn: %d, nnn: %d\n", opcode, x, y, n, nn, nnn);

    switch (opcode) {
        case 0x0000:
            switch (nn) {
                case 0x00E0: // Clear the screen
                    for (int i = 0; i < 64 * 32; i++) {
                        chip8->screen[i] = 0;
                    }
                    break;
                case 0x00EE: // Return from a subroutine
                    // Pop the last address from the stack and set the program counter to that address
                    chip8->PC = chip8->stack[--chip8->SP];
                    break;
                default:
                    printf("Unknown opcode: 0x%04X\n", instruction);
                    break;
            }
            break;

        case 0x1000: // Jump to address NNN
            chip8->PC = nnn;
            break;
        
        case 0x2000: // Call subroutine at NNN
            // Push the current program counter onto the stack and set the program counter to NNN
            chip8->stack[chip8->SP++] = chip8->PC;
            chip8->PC = nnn;
            break;
        
        case 0x3000:
            // Skip the next instruction if VX equals NN
            if (chip8->V[x] == nn) {
                chip8->PC += 2;
            }
            break;
        
        case 0x4000:
            // Skip the next instruction if VX does not equal NN
            if (chip8->V[x] != nn) {
                chip8->PC += 2;
            }
            break;
        
        case 0x5000:
            // Skip the next instruction if VX equals VY
            if (chip8->V[x] == chip8->V[y]) {
                chip8->PC += 2;
            }
            break;
        
        case 0x9000:
            // Skip the next instruction if VX does not equal VY
            if (chip8->V[x] != chip8->V[y]) {
                chip8->PC += 2;
            }
            break;
        
        case 0x6000:
            // Set VX to NN
            chip8->V[x] = nn;
            break;
        
        case 0x7000:
            // Add NN to VX (carry flag is not changed)
            chip8->V[x] += nn;
            break;
        
        case 0x8000:
            // Actual instuction is decided by the last nibble of the instruction
            switch(n) {
                case 0x0: // Set VX to the value of VY
                    chip8->V[x] = chip8->V[y];
                    break;
                case 0x1: // Set VX to VX OR VY
                    chip8->V[x] |= chip8->V[y];
                    break;
                case 0x2: // Set VX to VX AND VY
                    chip8->V[x] &= chip8->V[y];
                    break;
                case 0x3: // Set VX to VX XOR VY
                    chip8->V[x] ^= chip8->V[y];
                    break;
                case 0x4: // Add VY to VX. Set VF to 1 if there's a carry, and to 0 if there isn't
                    if (chip8->V[x] + chip8->V[y] > 255) {
                        chip8->V[0xF] = 1; // Set carry flag
                    } else {
                        chip8->V[0xF] = 0; // Clear carry flag
                    }
                    chip8->V[x] += chip8->V[y];
                    break;
                case 0x5: // Subtract VY from VX. Set VF to 0 if there's a borrow, and 1 if there isn't
                    if (chip8->V[x] < chip8->V[y]) {
                        chip8->V[0xF] = 0; // Set borrow flag
                    } else {
                        chip8->V[0xF] = 1; // Clear borrow flag
                    }
                    chip8->V[x] -= chip8->V[y];
                    break;
                case 0x7: // Set VX to VY minus VX. Set VF to 0 if there's a borrow, and 1 if there isn't
                    if (chip8->V[y] < chip8->V[x]) {
                        chip8->V[0xF] = 0; // Set borrow flag
                    } else {
                        chip8->V[0xF] = 1; // Clear borrow flag
                    }
                    chip8->V[x] = chip8->V[y] - chip8->V[x];
                    break;
                case 0x6:
                    // Set VX to the value of VY, shift VX one bit to the right, and set VF to 1 if the bit that was shifted out is 1, and to 0 if it isn't
                    chip8->V[0xF] = chip8->V[x] & 0x1; // Get the least significant bit of VX and set it to VF
                    chip8->V[x] >>= 1; // Shift VX one bit to the right
                    break;
                case 0xE:
                    // Set VX to the value of VY, shift VX one bit to the left, and set VF to 1 if the bit that was shifted out is 1, and to 0 if it isn't
                    chip8->V[0xF] = (chip8->V[x] & 0x80) >> 7; // Get the most significant bit of VX and set it to VF
                    chip8->V[x] <<= 1; // Shift VX one bit to the left
                    break;
            }
        
            break;
        
        case 0xA000:
            // Set I to the address NNN
            chip8->I = nnn;
            break;
        
        case 0xB000:
            // Jump to the address NNN plus V0
            chip8->PC = nnn + chip8->V[0];
            break;
        
        case 0xC000:
            // Set VX to a random byte AND NN
            chip8->V[x] = (rand() % 256) & nn;
            break;
        
        case 0xD000:
            // Draw a sprite at coordinate (VX, VY) that has a width of 8 pixels and a height of N pixels. Each row of 8 pixels is read as bit-coded starting from memory location I
            // Set VF to 1 if any screen pixels are flipped from set to unset when the sprite is drawn, and to 0 if that doesn't happen
            uint16_t x_coord = chip8->V[x] % 64; // Get the X coordinate and wrap it around the screen width
            uint16_t y_coord = chip8->V[y] % 32; // Get the Y coordinate and wrap it around the screen height
            chip8->V[0xF] = 0; // Clear the collision flag

            for (int row = 0; row < n; row++) {
                // Get the Nth byte of the sprite from memory, starting at address I
                uint8_t sprite_byte = chip8->memory[chip8->I + row];

                for (int col = 0; col < 8; col++) {
                    // Clip the sprite to the screen boundaries
                    if (x_coord + col >= 64 || y_coord + row >= 32) {
                        continue;
                    }

                    // Get the current pixel value from the sprite byte
                    uint8_t pixel = sprite_byte & (0x80 >> col);

                    // Get the current pixel value from the screen buffer
                    uint8_t screen_pixel = chip8->screen[y_coord * 64 + x_coord + col];

                    // If the sprite pixel is 1 and the screen pixel is 0, set the collision flag
                    if (pixel && !screen_pixel) {
                        chip8->V[0xF] = 1;
                    }

                    // Set the screen pixel to the sprite pixel XOR the current screen pixel
                    chip8->screen[y_coord * 64 + x_coord + col] ^= pixel;
                }
            }
            break;
        
        case 0xE000:
            switch (nn) {
                case 0x9E: // Skip the next instruction if the key stored in VX is pressed
                    if (chip8->keyboard[chip8->V[x]]) {
                        chip8->PC += 2;
                    }
                    break;
                case 0xA1: // Skip the next instruction if the key stored in VX isn't pressed
                    if (!chip8->keyboard[chip8->V[x]]) {
                        chip8->PC += 2;
                    }
                    break;
                default:
                    printf("Unknown opcode: 0x%04X\n", instruction);
                    break;
            }
            break;
        
        case 0xF000:
            switch (nn) {
                case 0x07: // Set VX to the value of the delay timer
                    chip8->V[x] = chip8->delay_timer;
                    break;
                case 0x15: // Set the delay timer to VX
                    chip8->delay_timer = chip8->V[x];
                    break;
                case 0x18: // Set the sound timer to VX
                    chip8->sound_timer = chip8->V[x];
                    break;
                case 0x1E: // Add VX to I. VF is not affected
                    chip8->I += chip8->V[x];
                    break;
                case 0x0A: // Wait for a key press, and store the value of the key in VX
                    uint8_t key_pressed = 0;  

                    for (int i = 0; i < 16; i++) {
                        if (chip8->keyboard[i]) {
                            chip8->V[x] = i;
                            key_pressed = 1;
                        }
                    }

                    // If no key is pressed, decrement the program counter to repeat this instruction
                    if (!key_pressed) {
                        chip8->PC -= 2;
                    }
                    break;
                case 0x29: // Set I to the location of the sprite for the character in VX. Characters 0-F (in hexadecimal) are represented by a 4x5 font
                    chip8->I = chip8->V[x] * 5;
                    break;
                case 0x33: // Store the binary-coded decimal representation of VX at addresses I, I+1, and I+2
                    chip8->memory[chip8->I] = chip8->V[x] / 100; // Hundreds digit
                    chip8->memory[chip8->I + 1] = (chip8->V[x] / 10) % 10; // Tens digit
                    chip8->memory[chip8->I + 2] = chip8->V[x] % 10; // Ones digit
                    break;
                case 0x55: // Store V0 to VX in memory starting at address I. I is not modified
                    for (int i = 0; i <= x; i++) {
                        chip8->memory[chip8->I + i] = chip8->V[i];
                    }
                    break;
                case 0x65: // Fill V0 to VX with values from memory starting at address I. I is not modified
                    for (int i = 0; i <= x; i++) {
                        chip8->V[i] = chip8->memory[chip8->I + i];
                    }
                    break;
                default:
                    printf("Unknown opcode: 0x%04X\n", instruction);
                    break;
            }
                

        default:
            printf("Unknown opcode: 0x%04X\n", instruction);
            break;
    }
}
