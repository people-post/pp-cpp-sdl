# pp's patches to SDL

SDL here is upstream [SDL 3.4.16](https://github.com/libsdl-org/SDL/tree/release-3.4.16) and
[SDL_image 3.2.4](https://github.com/libsdl-org/SDL_image/tree/release-3.2.4) plus the patches below, each its own
commit in this repository's history. Keep the fork thin: a patch is small and documented here. pp does not offer its
patches upstream under its current policy (pp-specs cpp-source-layout CS022, amended); each is kept so that it could
be offered if that changes.
When SDL is bumped, each patch is re-applied (or dropped, once upstream has it) and this list is updated.

The patches are grouped by concern. Each concern keeps its own list and its own checks; a change to the core and
platform layer is reviewed for both other concerns.

## UI: windows, video, input, OpenGL

| Patch | Files | Commit | Upstream could take it |
| --- | --- | --- | --- |
| The macOS Pinyin IME no longer swallows backspace: `unmarkText` returns early when nothing is being composed. | `sdl3/src/video/cocoa/SDL_cocoakeyboard.m` | 0c1ad8d | yes |
| iOS sends the `UITextField`'s marked text as `SDL_EVENT_TEXT_EDITING` (caret and length in UTF-32 characters, like Cocoa), and an empty one when the composition ends, before any committed text; `resetTextState` clears it (`sendMarkedText`, `hasMarkedText`). | `sdl3/src/video/uikit/SDL_uikitviewcontroller.m` | f00f4f8 | yes |

Checks: CI compiles every platform (Linux, Windows, macOS, Android, iOS). The IME behaviour is checked by hand on a
Mac and an iPhone with the Pinyin keyboard.

## Media: camera and audio

| Patch | Files | Commit | Upstream could take it |
| --- | --- | --- | --- |
| CoreMedia format and in-range frame-rate negotiation; `activeFormat` and frame durations applied together on iOS; `SDL.camera.coremedia.min_frame_ns` / `max_frame_ns` properties. | `sdl3/src/camera/coremedia/SDL_camera_coremedia.m` | 316c33b | — |
| Bounded iOS rear-camera zoom with progress feedback (`SDL.camera.coremedia.zoom_*` properties). | `sdl3/src/camera/coremedia/SDL_camera_coremedia.m` | 094235b | — |
| The camera still opens when a frame duration is rejected (logged; the properties show the applied rate). | `sdl3/src/camera/coremedia/SDL_camera_coremedia.m` | 82655c6 | — |
| Closing a camera waits for the frame in progress, and nothing is touched after destroy, on backends with their own callback thread (CoreMedia, Android, Emscripten); others keep upstream's locking. | `sdl3/src/camera/SDL_camera.c`, `SDL_syscamera.h`, `coremedia/SDL_camera_coremedia.m`, `android/SDL_camera_android.c` | 4eee0b8, 0e762f1 | yes |

Details, lock order and how to stress it: [COREMEDIA_CAMERA.md](COREMEDIA_CAMERA.md). Checks: CI compiles every
platform; camera open/close stress and frame-time checks run on devices.

No audio patches.

## Core and platform layer: init, events, threads, the Android activity, the iOS and macOS lifecycle

No patches. SDL 3.4.16 itself was taken for the iOS UIScene lifecycle.
