#ifndef IMAGE_MOVING_H
#define IMAGE_MOVING_H

#include <SDL2/SDL_error.h>
#include <SDL2/SDL_keycode.h>
#include <SDL2/SDL_video.h>
#include <stdio.h>
#include <string.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_timer.h>

#define C_WHITE 255, 255, 255, 255

#define SCREEN_WIDTH 720

static const char *IMG_RELPATH = "../res/image.jpg";

bool imageMoving(const char *exeDir) {
    // Create absolute img path
    char imgPath[1024];
    snprintf(imgPath, sizeof(imgPath), "%s/%s", exeDir, IMG_RELPATH);

    // Initialize SDL runtime
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0) {
        printf("Cannot initialize SDL. Error: %s", SDL_GetError());
        return 1;
    }

    // Init image runtime
    if (!(IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG))) {
        printf("Cannot initialize the IMAGE runtime. Error: %s",
               SDL_GetError());
        return false;
    }

    // Create window
    SDL_Window *window = SDL_CreateWindow(
        "Moving image", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (window == NULL) {
        printf("Cannot create window. Error: %s", SDL_GetError());
        return false;
    }

    // Create renderer
    SDL_Renderer *renderer =
        SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL) {
        printf("Cannot create renderer. Error: %s", SDL_GetError());
        return false;
    }

    // Load image into surface
    SDL_Surface *imgSur = IMG_Load(imgPath);
    if (imgSur == NULL) {
        printf("Cannot load image. Error: %s", SDL_GetError());
        return false;
    }

    // Load image into texture to load into GPU
    SDL_Texture *imgTexture = SDL_CreateTextureFromSurface(renderer, imgSur);

    // Free the surface memory
    SDL_FreeSurface(imgSur);

    // Rectangle to handle image
    SDL_Rect imgRect;
    SDL_QueryTexture(imgTexture, NULL, NULL, &imgRect.w, &imgRect.h);
    imgRect.x = SCREEN_WIDTH / 2.0f - imgRect.w / 2.0f;
    imgRect.y = SCREEN_HEIGHT / 2.0f - imgRect.h / 2.0f;

    bool isRunnig = true;

    uint16_t ui16RotationAng = 0;

    // Main loop
    while (isRunnig) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                isRunnig = false;
            }
            if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                case SDLK_a:
                    if (ui16RotationAng < 350)
                        ui16RotationAng += 10;
                    else
                        ui16RotationAng = 0;
                    break;
                case SDLK_s:
                    if (ui16RotationAng >= 10)
                        ui16RotationAng -= 10;
                    else
                        ui16RotationAng = 360;
                    break;
                default:
                    break;
                }
                printf("Current image angle: %d\n", ui16RotationAng);
            }
        }

        SDL_Rect sRotRect = imgRect;
        const SDL_Point sRotPoint =
            (const SDL_Point){.x = imgRect.w / 2, .y = imgRect.h / 2};

        SDL_SetRenderDrawColor(renderer, C_WHITE);
        SDL_RenderClear(renderer);
        if (SDL_RenderCopyEx(renderer, imgTexture, &imgRect, &sRotRect,
                             (const double)ui16RotationAng, &sRotPoint,
                             SDL_FLIP_NONE) < 0) {
            printf("Error: Cannot rotate the texture!");
        }

        SDL_RenderPresent(renderer);

        SDL_Delay(1000 / 60.0f);
    }

    // Destroy all objects
    SDL_DestroyTexture(imgTexture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return true;
}

#endif // !IMAGE_MOVING_H
