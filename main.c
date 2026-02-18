#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "chip8.c"

void draw(struct Chip8 *chip8);

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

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

    if (!SDL_CreateWindowAndRenderer("Hello World", 800, 600, 0, &window, &renderer)) {
        SDL_Log("Couldn't create window and renderer: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Log("Window and renderer created successfully\n");

    SDL_SetRenderLogicalPresentation(renderer, 64, 32, SDL_LOGICAL_PRESENTATION_LETTERBOX);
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
                        case SDL_SCANCODE_SPACE:
                            // Reset the program
                            init_chip8(&chip8);
                            load_program(&chip8, argv[1]);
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

        // We update our timer ever 12 ticks, and run at 12*60 = 720Hz
        for (int i = 0; i < 12; i++) {
            uint16_t instruction = fetch_instruction(&chip8);
            execute(&chip8, instruction);

            SDL_Delay(1000 / 60 / 12); // Delay to run at ~60Hz
        }

        update_timers(&chip8);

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

    for (int i = 0; i < 64 * 32; i++) {
        if (chip8->screen[i] == 0) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        }
        SDL_RenderPoint(renderer, i % 64, i / 64);
    }

    SDL_RenderPresent(renderer);
}