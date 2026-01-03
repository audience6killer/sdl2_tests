#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL_image.h>
#include "SDL2/SDL.h"

#define C_WHITE 255,255,255,255
#define SCREEN_HEIGHT   720
#define SCREEN_WIDTH    720

static const char *REL_IMAGE_PATH = "../res/image.bmp";

int showImage (const char* exeDir) {

  char absImgPath[1024];

  snprintf(absImgPath, sizeof(absImgPath), "%s/%s", exeDir, REL_IMAGE_PATH);
  
  if ( SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0)
  {
    printf("Cannot initialize SDL. Error: %s", SDL_GetError());
    return 1;
  }

  SDL_Window *window = NULL;
  window = SDL_CreateWindow("Image window", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
  
  if(window == NULL)
  {
    printf("Cannot create the window!");
  }

  SDL_Renderer *render = SDL_CreateRenderer(window, 0, SDL_RENDERER_ACCELERATED); 

  // Surface to load the Image
  SDL_Surface *imgSurface = IMG_Load(absImgPath);

  if(imgSurface == NULL)
  {
    printf("Cannot find image. Error: %s", SDL_GetError());
    return 1;
  }

  // Load our image into our graphics hardware memory
  SDL_Texture *texture = SDL_CreateTextureFromSurface(render, imgSurface);

  // Now we can clear our imgSurface
  SDL_FreeSurface(imgSurface);

  SDL_Rect imgDest;
  SDL_QueryTexture(texture, NULL, NULL, &imgDest.w, &imgDest.h);
  imgDest.x = SCREEN_WIDTH / 2 - imgDest.w / 2;
  imgDest.y = SCREEN_HEIGHT / 2 - imgDest.h / 2;
  
  SDL_Event event;
  bool isRunning = true;

  while(isRunning)
  {

    SDL_PollEvent(&event);
    if(event.type == SDL_QUIT)
      isRunning = false;

    // Begin rendering process
    SDL_SetRenderDrawColor(render, C_WHITE);
    SDL_RenderClear(render);
    SDL_RenderCopy(render, texture, NULL, &imgDest);

    SDL_RenderPresent(render);

    SDL_Delay(1000 / 60);
  }

  printf("Closing the window\n");
  SDL_DestroyRenderer(render);
  SDL_DestroyTexture(texture);
  SDL_DestroyWindow(window);

  SDL_Quit();

  return 0;
}
