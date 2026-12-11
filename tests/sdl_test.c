/* SDL3 and SDL3_image link and work under their standard names, at the versions in UPSTREAM.json: the event and
 * video subsystems start (dummy drivers), and a BMP written by SDL is read back by SDL3_image. */

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <stdio.h>

static int fail(const char* what) {
  fprintf(stderr, "FAIL: %s: %s\n", what, SDL_GetError());
  return 1;
}

int main(void) {
  if (SDL_GetVersion() != SDL_VERSIONNUM(3, 4, 16)) {
    return fail("SDL version is not 3.4.16");
  }
  if (IMG_Version() != SDL_VERSIONNUM(3, 2, 4)) {
    return fail("SDL_image version is not 3.2.4");
  }
  if (!SDL_Init(SDL_INIT_EVENTS | SDL_INIT_VIDEO)) {
    return fail("SDL_Init");
  }

  SDL_Surface* surface = SDL_CreateSurface(4, 3, SDL_PIXELFORMAT_RGBA32);
  if (!surface || !SDL_FillSurfaceRect(surface, NULL, SDL_MapSurfaceRGBA(surface, 10, 20, 30, 255))) {
    return fail("SDL_CreateSurface");
  }
  SDL_IOStream* io = SDL_IOFromDynamicMem();
  if (!io || !SDL_SaveBMP_IO(surface, io, false) || SDL_SeekIO(io, 0, SDL_IO_SEEK_SET) != 0) {
    return fail("SDL_SaveBMP_IO");
  }
  SDL_Surface* loaded = IMG_Load_IO(io, true);
  if (!loaded || loaded->w != 4 || loaded->h != 3) {
    return fail("IMG_Load_IO");
  }
  Uint8 r = 0, g = 0, b = 0, a = 0;
  if (!SDL_ReadSurfacePixel(loaded, 1, 1, &r, &g, &b, &a) || r != 10 || g != 20 || b != 30) {
    return fail("pixel read back");
  }

  SDL_DestroySurface(loaded);
  SDL_DestroySurface(surface);
  SDL_Quit();
  printf("SDL %d.%d.%d, SDL_image %d.%d.%d: ok\n", SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),
         SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()),
         SDL_VERSIONNUM_MAJOR(IMG_Version()), SDL_VERSIONNUM_MINOR(IMG_Version()), SDL_VERSIONNUM_MICRO(IMG_Version()));
  return 0;
}
