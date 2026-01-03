#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <libgen.h>
#include <stdio.h>
#include <string.h>

// #include "draw_pixels.h"
#include "collide.h"
#include "image_moving.h"
#include "show_image.h"

int main(int argc, char *argv[]) {

    // Get exec path
    char exePath[1024];
    strcpy(exePath, argv[0]);

    char *exeDir = dirname(exePath);

    // showImage(exeDir);
    bool ret = collideObjects(exeDir);
    // bool ret = imageMoving(exeDir);
    if (!ret)
        printf("Failed to run collide objects!\n");
    else
        printf("CollideObjects successfully ended\n");

    return 0;
}
