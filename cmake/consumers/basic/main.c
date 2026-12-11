/* The consumer's defaults took: the 2D renderer is there (software, on a surface), and the camera is not. */

#include <SDL3/SDL.h>

#include <stdio.h>

int main(void) {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
    return 1;
  }
  SDL_Surface* surface = SDL_CreateSurface(8, 8, SDL_PIXELFORMAT_RGBA32);
  SDL_Renderer* renderer = surface ? SDL_CreateSoftwareRenderer(surface) : NULL;
  if (!renderer) {
    fprintf(stderr, "no renderer: %s\n", SDL_GetError());
    return 1;
  }
  if (SDL_Init(SDL_INIT_CAMERA)) {
    fprintf(stderr, "the camera subsystem is on, but the consumer turned it off\n");
    return 1;
  }
  SDL_DestroyRenderer(renderer);
  SDL_DestroySurface(surface);
  SDL_Quit();
  printf("renderer on, camera off: ok\n");
  return 0;
}
