# Agent guide for pp-cpp-sdl

Read the [common agent guide](https://github.com/people-post/pp-specs/blob/main/agents/COMMON.md) first. This file adds
what is specific to this repository.

## What this repository is

pp's SDL: SDL 3 and SDL_image (`sdl3/`, `sdl3_image/`) with pp's patches, built as one static library under the
standard targets `SDL3::SDL3` and `SDL3_image::SDL3_image`, with pp's default options. It owns the fork and its
build; what an app draws or plays with SDL is not here.

## What it builds on

Nothing pinned. Linux needs the X11 and OpenGL development headers (README, "Build").

## Docs

- [README.md](README.md): the targets, pp's default options, building, the release flow.
- [docs/PATCHES.md](docs/PATCHES.md): every patch, by concern, with its commit; read it before changing SDL code.
- [docs/BUILD.md](docs/BUILD.md): adding it to another project. [docs/COREMEDIA_CAMERA.md](docs/COREMEDIA_CAMERA.md):
  the Apple camera driver's patches in detail.
- [UPSTREAM.json](UPSTREAM.json): the upstream versions and the third-party components.
- [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md): every third-party component, its licence and its licence text.

## Build, test and checks

```bash
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
./scripts/check_format.sh          # clang-format 23.1.5; only this repository's own sources
python3 scripts/check_third_party_notices.py   # THIRD_PARTY_NOTICES.md matches UPSTREAM.json and the licence files
```

CI builds and tests on Linux, Windows and macOS, compiles for Android and iOS, runs `pp_sdl_test` under ASan and
UBSan, and builds `cmake/consumers/basic` (another project that changes the defaults) and `cmake/consumers/conflict`
(a second SDL3, which must be refused).

## Rules here

- **Keep the fork thin.** A patch is small, is its own commit, and gets a row in `docs/PATCHES.md` with that commit
  and the reason. New patches mark their changed lines with a `pp:` comment, and a changed SDL file says so in a
  line under its licence header (the zlib licence asks altered sources to be marked). Nothing is offered upstream.
- **Third-party notices stay true.** A new or bumped component gets its `UPSTREAM.json` entry and its section in
  `THIRD_PARTY_NOTICES.md`; the check fails until both match. A licence choice or an unclear obligation is not decided
  here: ask. Upstream copyright lines are never edited.
- **Patches are grouped by concern** (UI; media: camera and audio; core and platform). A core or platform patch is
  reviewed for the other two concerns.
- **One SDL3 per build.** Configure stops if another SDL3 is already there, since it would lack the patches.
- **Options are defaults a consumer may set first:** set SDL's own option variables, never a cache value of the
  consumer's.
- **Some paths need real hardware.** Camera, audio devices (ALSA, CoreAudio) and the iOS audio session can't run on CI
  runners: check such a patch on a device or a machine with sound, and say how in the pull request.
- **The SDL trees are not formatted;** only this repository's own CMake, tests and scripts are.

## Common tasks

| Task | Where to look |
|------|---------------|
| Patch SDL | the file under `sdl3/` or `sdl3_image/`, a row in `docs/PATCHES.md` |
| Change a default option | `CMakeLists.txt`, README "Defaults" |
| Extend the test | `tests/sdl_test.c` |
| Update SDL | `UPSTREAM.json`, reapply each patch in `docs/PATCHES.md`, `THIRD_PARTY_NOTICES.md` (line ranges too) |
| Release | README: version bump last, tag the green merge commit |
