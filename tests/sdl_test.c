/* SDL3 and SDL3_image link and work under their standard names, at the versions in UPSTREAM.json: the event and
 * video subsystems start (dummy drivers), a BMP written by SDL is read back by SDL3_image, and SDL3_image's own
 * JPEG and PNG encoders (tiny_jpeg, miniz) write an image that reads back at its size. The sanitizers job runs this
 * under ASan + UBSan: the encoders are vendored C that pp patches (docs/PATCHES.md). */

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <stdio.h>

static int fail(const char* what) {
  fprintf(stderr, "FAIL: %s: %s\n", what, SDL_GetError());
  return 1;
}

/* Saves `surface` with `save`, reads it back, and checks the size: a lossy JPEG's pixels are not compared. */
static int round_trip(SDL_Surface* surface, bool (*save)(SDL_Surface*, SDL_IOStream*, bool), const char* what) {
  SDL_IOStream* io = SDL_IOFromDynamicMem();
  if (!io || !save(surface, io, false) || SDL_SeekIO(io, 0, SDL_IO_SEEK_SET) != 0) {
    return fail(what);
  }
  SDL_Surface* loaded = IMG_Load_IO(io, true);
  if (!loaded || loaded->w != surface->w || loaded->h != surface->h) {
    return fail(what);
  }
  SDL_DestroySurface(loaded);
  return 0;
}

static bool save_jpg_low(SDL_Surface* surface, SDL_IOStream* io, bool closeio) {
  return IMG_SaveJPG_IO(surface, io, closeio, 10);
}

static bool save_jpg_high(SDL_Surface* surface, SDL_IOStream* io, bool closeio) {
  return IMG_SaveJPG_IO(surface, io, closeio, 100);
}

static bool save_png(SDL_Surface* surface, SDL_IOStream* io, bool closeio) {
  return IMG_SavePNG_IO(surface, io, closeio);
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

  /* Noise and edges, not a flat fill: the encoders' long codes and back-references only run on varied pixels. */
  SDL_Surface* photo = SDL_CreateSurface(97, 61, SDL_PIXELFORMAT_RGBA32);
  if (!photo) {
    return fail("SDL_CreateSurface (photo)");
  }
  Uint32 seed = 12345;
  for (int y = 0; y < photo->h; ++y) {
    Uint8* row = (Uint8*)photo->pixels + (size_t)y * (size_t)photo->pitch;
    for (int x = 0; x < photo->w * 4; ++x) {
      seed = seed * 1103515245u + 12345u;
      row[x] = (x / 4 + y) % 16 < 8 ? (Uint8)(seed >> 24) : (Uint8)(x * 7 + y * 3);
    }
  }
  if (round_trip(photo, save_jpg_low, "JPEG round trip (quality 10)") != 0 ||
      round_trip(photo, save_jpg_high, "JPEG round trip (quality 100)") != 0 ||
      round_trip(photo, save_png, "PNG round trip") != 0) {
    return 1;
  }
  SDL_DestroySurface(photo);
  SDL_Quit();
  printf("SDL %d.%d.%d, SDL_image %d.%d.%d: ok\n", SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),
         SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()),
         SDL_VERSIONNUM_MAJOR(IMG_Version()), SDL_VERSIONNUM_MINOR(IMG_Version()), SDL_VERSIONNUM_MICRO(IMG_Version()));
  return 0;
}
