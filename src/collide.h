#ifndef COLLIDE_H
#define COLLIDE_H

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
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

#define C_PURPLE 0xFFFF0070
#define C_RED 0xFF0000FF
#define C_GREEN 0xFF00FF00
#define C_BLUE 0xFFFF0000
#define C_YELLOW 0xFF00FFFF
#define C_CYAN 0xFFFFFF00
#define C_ORANGE 0xFF00A5FF
#define C_PINK 0xFFFFC0CB
#define C_LIME 0xFF00FF80
#define C_SKY_BLUE 0xFFEBCE87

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

typedef struct {
    u16 id;
    u16 width;
    u16 height;
    f32 angle;
    f32 scale;
    u32 color;
    u32 mass;
    f32 boundingBox;
    vect2d vel;
    vect2d pos;
} SquareObject;

static SquareObject squares[10];
static SquareObject *psSelectObj;
const u16 SQUARE_OBJ_LEN = sizeof(squares) / sizeof(SquareObject);

const u32 COLORS[] = {C_PURPLE, C_RED,    C_GREEN, C_BLUE, C_YELLOW,
                      C_CYAN,   C_ORANGE, C_PINK,  C_LIME, C_SKY_BLUE};
const u16 COLORS_LEN = sizeof(COLORS) / sizeof(u32);

void initializeSquareObjects(void) {
    for (u16 i = 0; i < SQUARE_OBJ_LEN; i++) {
        SquareObject *sqr = &squares[i];
        sqr->width = SCREEN_WIDTH / 6.0f; // Consistent size for testing
        sqr->height = SCREEN_HEIGHT / 6.0f;
        sqr->scale = 1.0f;
        sqr->boundingBox =
            sqr->scale *
            (sqrtf(sqr->width * sqr->width + sqr->height * sqr->height) / 2.0f);

        // Margin is the radius. We must spawn between [margin] and [Limit -
        // margin]
        int margin = (int)sqr->boundingBox + 1;
        int safeWidth = SCREEN_WIDTH - (2 * margin);
        int safeHeight = SCREEN_HEIGHT - (2 * margin);

        // If the square is too big for the screen, center it
        sqr->pos.x = (safeWidth > 0) ? (margin + (rand() % safeWidth))
                                     : (SCREEN_WIDTH / 2.0f);
        sqr->pos.y = (safeHeight > 0) ? (margin + (rand() % safeHeight))
                                      : (SCREEN_HEIGHT / 2.0f);

        sqr->vel.x = (f32)((rand() % 20) - 10);
        sqr->vel.y = (f32)((rand() % 20) - 10);
        sqr->angle = (f32)(rand() % 360);
        sqr->color = COLORS[rand() % COLORS_LEN];
    }
}

void inverseMapping(SquareObject *obj) {
    f32 rad = -obj->angle * (3.14159265f / 180.0f);
    f32 cosA = cosf(rad);
    f32 sinA = sinf(rad);

    f32 stepXi = cosA / obj->scale;
    f32 stepYi = sinA / obj->scale;
    f32 stepXj = -sinA / obj->scale;
    f32 stepYj = cosA / obj->scale;

    f32 hw = obj->width / 2.0f;
    f32 hh = obj->height / 2.0f;

    // 1. Calculate boundaries as SIGNED integers first
    int sI = (int)(obj->pos.x - obj->boundingBox);
    int sJ = (int)(obj->pos.y - obj->boundingBox);
    int eI = (int)(obj->pos.x + obj->boundingBox);
    int eJ = (int)(obj->pos.y + obj->boundingBox);

    // 2. CLAMP boundaries to screen dimensions (This prevents the crash!)
    if (sI < 0)
        sI = 0;
    if (sJ < 0)
        sJ = 0;
    if (eI > SCREEN_WIDTH)
        eI = SCREEN_WIDTH;
    if (eJ > SCREEN_HEIGHT)
        eJ = SCREEN_HEIGHT;

    // 3. Calculate initial offsets based on the CLAMPED start points
    f32 start_dx = (f32)sI - obj->pos.x;
    f32 start_dy = (f32)sJ - obj->pos.y;

    f32 rowX = (start_dx * cosA - start_dy * sinA) / obj->scale;
    f32 rowY = (start_dx * sinA + start_dy * cosA) / obj->scale;

    // 4. Use the clamped integers for the loops
    for (int j = sJ; j < eJ; j++) {
        f32 x = rowX;
        f32 y = rowY;

        for (int i = sI; i < eI; i++) {
            if (x >= -hw && x <= hw && y >= -hh && y <= hh) {
                // Now this is guaranteed to be within the pixels array
                scene.pixels[j * SCREEN_WIDTH + i] = obj->color;
            }
            x += stepXi;
            y += stepYi;
        }
        rowX += stepXj;
        rowY += stepYj;
    }
}

void basicObjectCollision(void) {
    for (u16 i = 0; i < SQUARE_OBJ_LEN; i++) {
        SquareObject *a = &squares[i];

        // 1. Update Position based on velocity
        // (Dividing by 6.0f as you did to control speed)
        a->pos.x += a->vel.x / 6.0f;
        a->pos.y += a->vel.y / 6.0f;

        // 2. Screen Boundary Collision (with Position Snapping)
        // Horizontal Walls
        if (a->pos.x < a->boundingBox) {
            a->pos.x = a->boundingBox;
            a->vel.x *= -1.0f;
        } else if (a->pos.x > SCREEN_WIDTH - a->boundingBox) {
            a->pos.x = SCREEN_WIDTH - a->boundingBox;
            a->vel.x *= -1.0f;
        }

        // Vertical Walls
        if (a->pos.y < a->boundingBox) {
            a->pos.y = a->boundingBox;
            a->vel.y *= -1.0f;
        } else if (a->pos.y > SCREEN_HEIGHT - a->boundingBox) {
            a->pos.y = SCREEN_HEIGHT - a->boundingBox;
            a->vel.y *= -1.0f;
        }

        // Apply a bit of auto-rotation for visual flair
        a->angle += 1.0f;

        // 3. Object-to-Object Collision Loop
        for (u16 j = i + 1; j < SQUARE_OBJ_LEN; j++) {
            SquareObject *b = &squares[j];

            f32 dx = b->pos.x - a->pos.x;
            f32 dy = b->pos.y - a->pos.y;

            // Optimization: Check squared distance first to avoid unnecessary
            // sqrtf
            f32 distanceSq = (dx * dx) + (dy * dy);
            f32 minDistance = a->boundingBox + b->boundingBox;
            f32 minDistanceSq = minDistance * minDistance;

            if (distanceSq < minDistanceSq) {
                f32 distance = sqrtf(distanceSq);
                if (distance == 0)
                    distance = 0.1f; // Prevent division by zero

                // Calculate Normal Vector
                f32 nx = dx / distance;
                f32 ny = dy / distance;

                // --- PHASE 1: Static Resolution (Push them apart) ---
                f32 overlap = minDistance - distance;
                a->pos.x -= nx * (overlap / 2.0f);
                a->pos.y -= ny * (overlap / 2.0f);
                b->pos.x += nx * (overlap / 2.0f);
                b->pos.y += ny * (overlap / 2.0f);

                // --- PHASE 2: Dynamic Resolution (The Impulse/Bounce) ---
                // Calculate relative velocity along the normal
                f32 relVelX = a->vel.x - b->vel.x;
                f32 relVelY = a->vel.y - b->vel.y;
                f32 dotProduct = (relVelX * nx) + (relVelY * ny);

                // Only resolve if they are actually moving towards each other
                if (dotProduct > 0) {
                    // For perfectly elastic collision with equal mass:
                    // We just subtract the impulse from 'a' and add to 'b'
                    a->vel.x -= dotProduct * nx;
                    a->vel.y -= dotProduct * ny;
                    b->vel.x += dotProduct * nx;
                    b->vel.y += dotProduct * ny;
                }
            }
        }
    }
}

bool collideObjects(const char *pcExeDir) {

    ASSERT(!SDL_Init(SDL_INIT_VIDEO), "SDL failed to initialize: %s\n",
           SDL_GetError());

    scene.window =
        SDL_CreateWindow("Collide Objects", SDL_WINDOWPOS_CENTERED_DISPLAY(0),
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

    srand(time(0));

    SDL_Event event;
    scene.quit = false;

    initializeSquareObjects();
    psSelectObj = &squares[0];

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
                if (psSelectObj->angle < 350)
                    psSelectObj->angle += 10;
                else
                    psSelectObj->angle = 0;
                printf("Current image angle: %.2f\n", psSelectObj->angle);
                break;
            case SDLK_e: // rotate clockwise
                if (psSelectObj->angle >= 10)
                    psSelectObj->angle -= 10;
                else
                    psSelectObj->angle = 360;
                printf("Current image angle: %.2f\n", psSelectObj->angle);
                break;
            case SDLK_w: // move up
                psSelectObj->pos.y += 10;
                if (SCREEN_HEIGHT - psSelectObj->pos.y <
                    psSelectObj->boundingBox)
                    psSelectObj->pos.y -= 10.0f;
                printf("Moving up. Current image y: %.2f\n",
                       psSelectObj->pos.y);
                break;
            case SDLK_s: // move down
                psSelectObj->pos.y -= 10;
                if (psSelectObj->pos.y < psSelectObj->boundingBox)
                    psSelectObj->pos.y += 10.0f;
                printf("Moving down. Current image y: %.2f\n",
                       psSelectObj->pos.y);
                break;
            case SDLK_d: // move right
                psSelectObj->pos.x += 10;
                if (SCREEN_WIDTH - psSelectObj->pos.x <
                    psSelectObj->boundingBox)
                    psSelectObj->pos.x -= 10;
                printf("Moving right. Current image y: %.2f\n",
                       psSelectObj->pos.x);
                break;
            case SDLK_a: // move left
                psSelectObj->pos.x -= 10;
                if (psSelectObj->pos.x <
                    psSelectObj->boundingBox) // Careful with u32 here!
                    psSelectObj->pos.x += 10.0f;
                printf("Moving left. Current image y: %.2f\n",
                       psSelectObj->pos.x);
                break;
            case SDLK_PLUS:
                psSelectObj->scale += 0.1;
                printf("Scale: %.2f\n", psSelectObj->scale);
                psSelectObj->boundingBox =
                    psSelectObj->scale *
                    (sqrtf(psSelectObj->width * psSelectObj->width +
                           psSelectObj->height * psSelectObj->height) /
                     2);
                break;
            case SDLK_MINUS:
                psSelectObj->scale -= 0.1;
                psSelectObj->boundingBox =
                    psSelectObj->scale *
                    (sqrtf(psSelectObj->width * psSelectObj->width +
                           psSelectObj->height * psSelectObj->height) /
                     2);
                printf("Scale: %.2f\n", psSelectObj->scale);
                break;
            case SDLK_n:
                // Get next object
                psSelectObj = psSelectObj != &squares[SQUARE_OBJ_LEN - 1]
                                  ? psSelectObj + 1
                                  : &squares[0];
                break;
            case SDLK_r: // reset square size
                psSelectObj->scale = 1.0f;
                break;
            default:
                break;
            }
        }

        basicObjectCollision();
        memset(scene.pixels, 0, sizeof(scene.pixels));

        for (u16 i = 0; i < SQUARE_OBJ_LEN; i++) {
            inverseMapping(&squares[i]);
        }

        SDL_UpdateTexture(scene.texture, NULL, scene.pixels, SCREEN_WIDTH * 4);
        SDL_RenderCopyEx(scene.renderer, scene.texture, NULL, NULL, 0.0, NULL,
                         SDL_FLIP_VERTICAL);
        SDL_RenderPresent(scene.renderer);
        SDL_Delay(1000 / 60.0f);
    }

    return true;
}

#endif // !COLLIDE_H
