# pp-cpp-sdl

People Post's SDL: [SDL 3.4.16](https://github.com/libsdl-org/SDL) and [SDL_image 3.2.4](https://github.com/libsdl-org/SDL_image)
with pp's patches, built as one static library
([pp-specs cpp-source-layout CS022](https://github.com/people-post/pp-specs/blob/main/programs/cpp-source-layout/DECISIONS.md)).

- **Targets:** `SDL3::SDL3` and `SDL3_image::SDL3_image`.
- **Patches:** [docs/PATCHES.md](docs/PATCHES.md), grouped by concern (UI; media; core and platform), each one its own
  commit. The fork stays thin; patches are not offered upstream under pp's current policy, but each is kept
  small and documented so it could be.
- **Provenance:** [UPSTREAM.json](UPSTREAM.json).

### Third-party notices

[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) lists the code from other authors that this repository carries (SDL,
SDL_image, and what they bundle), with the licence texts a product ships beside its binary (pp-specs cpp-source-layout
CS023). `UPSTREAM.json` lists the components; `scripts/check_third_party_notices.py`, pp-cpp-common's canonical check
copied unchanged, keeps the two in step and runs in CI's format job. When SDL is bumped, update both, and the line
ranges of licence texts quoted from headers.

## Defaults

Every SDL and SDL_image option is a default a consumer may set before adding this repository (CS015). pp's defaults:

| On | Off |
| --- | --- |
| video with OpenGL (desktop GL; OpenGL ES on Android and iOS), X11 on Linux, events, threads, file dialogs, camera, audio (PulseAudio and ALSA on Linux), D-Bus on desktop Linux (the portal file dialog), HIDAPI on Android | the 2D renderer, GPU, Vulkan, Wayland, PipeWire, D-Bus elsewhere, IBus, joystick, haptic, sensor |

SDL_image: the stb backend for PNG and JPEG, and SDL_image's built-in formats (BMP, GIF, LBM, PCX, PNM, QOI, SVG,
TGA, XCF, XPM, XV). This copy leaves out SDL_image's `external/` codec libraries (`UPSTREAM.json`): AVIF, JPEG XL,
TIFF and WebP, and the libpng and libjpeg backends, are not available, and configure stops if one of their switches is
set.

For example, a project that draws with SDL's renderer and needs no camera:

```cmake
set(SDL_RENDER ON)
set(SDL_CAMERA OFF)
add_subdirectory(pp-cpp-sdl)   # or pp_pin_make_available / FetchContent
```

The build may hold only one SDL3. If another SDL3 is already there, configure stops, because that copy would lack
pp's patches. Add this repository in its place and set SDL's options first.

## Build

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Linux needs the X11 and OpenGL development headers (Debian/Ubuntu: `libx11-dev libxext-dev libxcursor-dev
libxinerama-dev libxi-dev libxrandr-dev libxfixes-dev libgl-dev`; `libdbus-1-dev` adds the portal file dialog), or `SDL_X11` / `SDL_OPENGL` off. CI builds and
tests on Linux, Windows and macOS, compiles for Android and iOS, and builds a consumer that changes the defaults
([cmake/consumers/basic](cmake/consumers/basic/CMakeLists.txt)). Adding it to another project:
[docs/BUILD.md](docs/BUILD.md).

Release flow: land on `main`. A release bumps the version (`project(… VERSION)` in [CMakeLists.txt](CMakeLists.txt)) as
the last commit of the PR; once every check of that PR has passed, its merge commit on `main` is tagged `vX.Y.Z`.

## License

SDL and SDL_image are under the zlib license ([sdl3/LICENSE.txt](sdl3/LICENSE.txt),
[sdl3_image/LICENSE.txt](sdl3_image/LICENSE.txt)); SDL_image's `external/` codecs keep their own. This repository's
own files (the CMake, tests, scripts and docs) are MIT ([LICENSE](LICENSE)).
