# Building pp-cpp-sdl

## On its own

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

As the top-level project it builds its test (`PP_SDL_BUILD_TESTS`, on by default there), which runs with SDL's dummy
video and audio drivers.

## Inside another project

Add the repository's root at a release tag, with `pp_pin` and `pp_pin_make_available` (pp-cpp-common's
`cmake/PpFetchPin.cmake`), `FetchContent` or `add_subdirectory`, after setting any SDL option you want differently:

```cmake
include(FetchContent)
set(SDL_RENDER ON)            # optional: pp's defaults are in the README
FetchContent_Declare(pp_cpp_sdl
  GIT_REPOSITORY https://github.com/people-post/pp-cpp-sdl.git
  GIT_TAG v1.0.0)
FetchContent_MakeAvailable(pp_cpp_sdl)
target_link_libraries(your_target PRIVATE SDL3_image::SDL3_image SDL3::SDL3)
```

What it needs and what it reads:

- **CMake** 3.24 or newer.
- **Languages:** C and C++ (`project()` must enable both; SDL enables Objective-C itself on Apple systems).
- **Linux:** the X11 and OpenGL development headers while `SDL_X11` and `SDL_OPENGL` are on (configure says which
  packages); PulseAudio, ALSA and D-Bus (`libdbus-1-dev`, loaded at run time; without it file dialogs fall back to
  `zenity`) are used when found.
- **Android and iOS:** the toolchain's usual settings (CI: NDK 28.0.13004108, arm64-v8a, android-24, `c++_static`;
  iOS arm64, 15.0). On iOS, `SDL3::SDL3` links the GameController framework.
- **Options:** SDL's and SDL_image's own (`SDL_*`, `SDLIMAGE_*`), each a default unless set first; and
  `PP_SDL_BUILD_TESTS` (default: on only as the top-level project). It sets no cache value, and no definition or option
  outside SDL's targets.
- **One SDL3:** configure stops when the build already has an SDL3 that is not this tree's.
- Every target is excluded from `all`: a consumer builds what it links.
