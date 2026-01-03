#ifndef DRAW_PIXELS_H
#define DRAW_PIXELS_H

#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>

#define ASSERT(_e, ...)                                                        \
    if (!(_e)) {                                                               \
        fprintf(stderr, __VA_ARGS__);                                          \
        exit(1);                                                               \
    }

#ifndef C_WHITE
#define C_WHITE 255, 255, 255, 255
#endif // !C_WHITE
#define SCREEN_HEIGHT 720
#define SCREEN_WIDTH 720

typedef uint32_t u32;
typedef float f32;
typedef uint16_t u16;

typedef struct {
    f32 x;
    f32 y;
} vect2d;

struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    u32 pixels[SCREEN_WIDTH * SCREEN_HEIGHT];
    bool quit;
} scene;

static u32 squareWidth = SCREEN_WIDTH / 4;
static u32 squareHeight = SCREEN_WIDTH / 4;
static f32 boundingBox = 0.0f;
static f32 scale = 1.0f;
static const u32 color = 0xFFFF0070;

void inverseMapping(f32 angle, const vect2d *sOrigin) {
    // 1. Pre-calculate trig and steps
    f32 rad = -angle * (3.14159265f / 180.0f);
    f32 cosA = cosf(rad);
    f32 sinA = sinf(rad);
    boundingBox =
        scale *
        (sqrtf(squareWidth * squareWidth + squareHeight * squareHeight) / 2);

    // How much 'x' and 'y' in Model Space change when we move 1 pixel on Screen
    f32 stepXi = cosA / scale;
    f32 stepYi = sinA / scale;
    f32 stepXj = -sinA / scale;
    f32 stepYj = cosA / scale;

    f32 hw = squareWidth / 2.0f;
    f32 hh = squareHeight / 2.0f;

    // 2. Find the starting point (Top-Left of bounding box)
    // We already know this is safe because of your input clamping
    u32 startI = (u32)(sOrigin->x - boundingBox);
    u32 startJ = (u32)(sOrigin->y - boundingBox);
    u32 endI = (u32)(sOrigin->x + boundingBox);
    u32 endJ = (u32)(sOrigin->y + boundingBox);

    // Initial distances from center for the very first pixel
    f32 start_dx = (f32)startI - sOrigin->x;
    f32 start_dy = (f32)startJ - sOrigin->y;

    // Initial Model Space coordinates (x, y) for the top-left pixel
    f32 rowX = (start_dx * cosA - start_dy * sinA) / scale;
    f32 rowY = (start_dx * sinA + start_dy * cosA) / scale;

    // 3. Optimized Loops
    for (u32 j = startJ; j < endJ; j++) {
        // Create a copy of the row starts so we can increment them horizontally
        f32 x = rowX;
        f32 y = rowY;

        for (u32 i = startI; i < endI; i++) {
            // Check boundaries (No multiplication needed here!)
            if (x >= -hw && x <= hw && y >= -hh && y <= hh) {
                scene.pixels[j * SCREEN_WIDTH + i] = color;
            }

            // Step horizontally
            x += stepXi;
            y += stepYi;
        }

        // Step vertically to the start of the next row
        rowX += stepXj;
        rowY += stepYj;
    }
}

bool drawPixels(const char *exeDir) {
    ASSERT(!SDL_Init(SDL_INIT_VIDEO), "SDL failed to initialize: %s\n",
           SDL_GetError());

    scene.window =
        SDL_CreateWindow("Draw Pixels", SDL_WINDOWPOS_CENTERED_DISPLAY(0),
                         SDL_WINDOWPOS_CENTERED_DISPLAY(0), SCREEN_WIDTH,
                         SCREEN_HEIGHT, SDL_WINDOW_ALLOW_HIGHDPI);
    ASSERT(scene.window, "failed to create SDL window: %s\n", SDL_GetError());

    scene.renderer =
        SDL_CreateRenderer(scene.window, -1, SDL_RENDERER_PRESENTVSYNC);
    ASSERT(scene.renderer, "failed to create SDL renderer: %s\n",
           SDL_GetError());

    scene.texture = SDL_CreateTexture(scene.renderer, SDL_PIXELFORMAT_ABGR8888,
                                      SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH,
                                      SCREEN_HEIGHT);
    ASSERT(scene.texture, "failed to create SDL texture: %s\n", SDL_GetError());

    SDL_Event event;
    scene.quit = false;
    u16 ui16RotationAng = 0;
    vect2d sTranslation = {
        .x = SCREEN_WIDTH / 2.0f,
        .y = SCREEN_HEIGHT / 2.0f,
    };

    while (!scene.quit) {
        if (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_QUIT:
                scene.quit = true;
                break;
            default:
                break;
            }
        }
        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
            case SDLK_q: // roate counter clockwise
                if (ui16RotationAng < 350)
                    ui16RotationAng += 10;
                else
                    ui16RotationAng = 0;
                printf("Current image angle: %d\n", ui16RotationAng);
                break;
            case SDLK_e: // rotate clockwise
                if (ui16RotationAng >= 10)
                    ui16RotationAng -= 10;
                else
                    ui16RotationAng = 360;
                printf("Current image angle: %d\n", ui16RotationAng);
                break;
            case SDLK_w: // move up
                sTranslation.y += 10;
                if (SCREEN_HEIGHT - sTranslation.y < boundingBox)
                    sTranslation.y -= 10.0f;
                printf("Moving up. Current image y: %.2f\n", sTranslation.y);
                break;
            case SDLK_s: // move down
                sTranslation.y -= 10;
                if (sTranslation.y < boundingBox)
                    sTranslation.y += 10.0f;
                printf("Moving down. Current image y: %.2f\n", sTranslation.y);
                break;
            case SDLK_d: // move right
                sTranslation.x += 10;
                if (SCREEN_WIDTH - sTranslation.x < boundingBox)
                    sTranslation.x -= 10;
                printf("Moving right. Current image y: %.2f\n", sTranslation.x);
                break;
            case SDLK_a: // move left
                sTranslation.x -= 10;
                if (sTranslation.x < boundingBox) // Careful with u32 here!
                    sTranslation.x += 10.0f;
                printf("Moving left. Current image y: %.2f\n", sTranslation.x);
                break;
            case SDLK_PLUS:
                scale += 0.1;
                printf("Scale: %.2f\n", scale);
                break;
            case SDLK_MINUS:
                scale -= 0.1;
                printf("Scale: %.2f\n", scale);
                break;
            case SDLK_r: // reset square size
                scale = 1.0f;
                break;
            default:
                break;
            }
        }

        memset(scene.pixels, 0, sizeof(scene.pixels));

        // drawRect(&sTranslation);
        // rotateMatrix(ui16RotationAng, &sTranslation);
        inverseMapping(ui16RotationAng, &sTranslation);

        SDL_UpdateTexture(scene.texture, NULL, scene.pixels, SCREEN_WIDTH * 4);
        SDL_RenderCopyEx(scene.renderer, scene.texture, NULL, NULL, 0.0, NULL,
                         SDL_FLIP_VERTICAL);
        SDL_RenderPresent(scene.renderer);
        SDL_Delay(1000 / 60.0f);
    }

    return true;
}

#endif // !DRAW_PIXELS_H
