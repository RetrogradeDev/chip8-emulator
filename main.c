#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "chip8.c"

void draw(struct Chip8 *chip8);

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

uint16_t ticks_per_second = 700;
bool paused = 0;
bool step = 0;

// Map our keyboard keys to 16 keys of the Chip8
uint8_t key_map[16] = {
    SDL_SCANCODE_X, // 0
    SDL_SCANCODE_1, // 1
    SDL_SCANCODE_2, // 2
    SDL_SCANCODE_3, // 3
    SDL_SCANCODE_Q, // 4
    SDL_SCANCODE_W, // 5
    SDL_SCANCODE_E, // 6
    SDL_SCANCODE_A, // 7
    SDL_SCANCODE_S, // 8
    SDL_SCANCODE_D, // 9
    SDL_SCANCODE_Z, // A
    SDL_SCANCODE_C, // B
    SDL_SCANCODE_4, // C
    SDL_SCANCODE_R, // D
    SDL_SCANCODE_F, // E
    SDL_SCANCODE_V, // F
};

int main(int argc, char *argv[]) {
    if (argc < 2) {
        SDL_Log("Usage: %s <rom>\n", argv[0]);

        return EXIT_FAILURE;
    }

    SDL_Log("Initializing SDL...\n");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Log("SDL initialized successfully\n");

    if (!SDL_CreateWindowAndRenderer("Hello World", 800, 530, 0, &window, &renderer)) {
        SDL_Log("Couldn't create window and renderer: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Log("Window and renderer created successfully\n");

    SDL_SetRenderLogicalPresentation(renderer, 400, 260, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_Log("Renderer configured successfully\n");

    struct Chip8 chip8;
    init_chip8(&chip8);

    SDL_Log("Chip8 initialized successfully\n");

    if (!load_program(&chip8, argv[1])) {
        SDL_Log("Failed to load program: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_Log("Program loaded successfully\n");

    /* Main loop */
    int running = 1;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = 0;
                    break;
                case SDL_EVENT_KEY_DOWN:
                    switch (event.key.scancode) {
                        case SDL_SCANCODE_ESCAPE:
                            running = 0;
                            break;
                        case SDL_SCANCODE_P:
                            paused = !paused;
                            break;
                        case SDL_SCANCODE_S:
                            step = 1;
                            break;
                        default:
                            for (int i = 0; i < 16; i++) {
                                if (event.key.scancode == key_map[i]) {
                                    key_down(&chip8, i);
                                }
                            }
                        }
                    break;
                case SDL_EVENT_KEY_UP:
                    for (int i = 0; i < 16; i++) {
                        if (event.key.scancode == key_map[i]) {
                            key_up(&chip8, i);
                        }
                    }
                    break;
            }
        }

        if (paused) {
            ticks_per_second = 0;
            SDL_Delay(50); // Sleep for a bit to prevent high CPU usage while paused
        }

        for (int i = 0; i < ticks_per_second / 60; i++) {
            uint16_t instruction = fetch_instruction(&chip8);
            execute(&chip8, instruction);

            SDL_Delay(1000 / ticks_per_second); // Delay to run at ~60Hz
        }

        if (step) {
            step = 0;
            uint16_t instruction = fetch_instruction(&chip8);
            execute(&chip8, instruction);
 
            update_timers(&chip8);
        }

        if (!paused) {
            update_timers(&chip8);
        }

        // Render the screen
        draw(&chip8);
    }

    /* Cleanup */
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}

void draw(struct Chip8 *chip8) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
    SDL_RenderLine(renderer, 0, 128, 256, 128); // Horizontal line separating the screen and the control area
    SDL_RenderLine(renderer, 256, 0, 256, 300); // Vertical line separating the screen and the data area
    
    // Draw the pixels
    for (int i = 0; i < 64 * 32; i++) {
        if (chip8->screen[i] == 0) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        }
        SDL_RenderFillRect(renderer, &(SDL_FRect){(i % 64) * 4, (i / 64) * 4, 4, 4});
    }

    // The space under the screen is used to display the ticks per second and control buttons
    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
    SDL_RenderDebugTextFormat(renderer, 10, 140, "Ticks per second: %d", ticks_per_second); // Too lazy to do ttf stuff
    SDL_RenderDebugTextFormat(renderer, 10, 160, "Paused: %s", paused ? "Yes" : "No");
    SDL_RenderDebugTextFormat(renderer, 10, 180, "Stepping: %s", step ? "Yes" : "No");

    // Render pause, step, reset and speed buttons
    SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
    SDL_RenderFillRect(renderer, &(SDL_FRect){10, 210, 60, 30}); // Pause button
    SDL_SetRenderDrawColor(renderer, 0, (paused ? 200 : 60), 0, 255);
    SDL_RenderFillRect(renderer, &(SDL_FRect){80, 210, 60, 30}); // Step button
    SDL_SetRenderDrawColor(renderer, 200, 0, 0, 255);
    SDL_RenderFillRect(renderer, &(SDL_FRect){150, 210, 60, 30}); // Reset button

    // Render the text on the buttons
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDebugTextFormat(renderer, 20, 220, "Pause");
    SDL_RenderDebugTextFormat(renderer, 90, 220, "Step");
    SDL_RenderDebugTextFormat(renderer, 160, 220, "Reset");

    // The area to the right of the screen is used to display the values of the registers and timers
    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
    for (int i = 0; i < 16; i++) {
        SDL_RenderDebugTextFormat(renderer, 270, 8 + i * 16, "V%X: %02X", i, chip8->V[i]);
    }
    SDL_RenderDebugTextFormat(renderer, 330, 10, "I: %03X", chip8->I);
    SDL_RenderDebugTextFormat(renderer, 330, 10 + 16, "DT: %02X", chip8->delay_timer);
    SDL_RenderDebugTextFormat(renderer, 330, 10 + 32, "ST: %02X", chip8->sound_timer);
    SDL_RenderDebugTextFormat(renderer, 330, 10 + 48, "PC: %03X", chip8->PC);
    SDL_RenderDebugTextFormat(renderer, 330, 10 + 64, "SP: %03X", chip8->SP);
    SDL_RenderDebugTextFormat(renderer, 330, 10 + 96, "OP: %03X", chip8->memory[chip8->PC - 2] << 8 | chip8->memory[chip8->PC - 1]);

    SDL_RenderPresent(renderer);
}