# pp's patches to SDL

SDL here is upstream [SDL 3.4.16](https://github.com/libsdl-org/SDL/tree/release-3.4.16) and
[SDL_image 3.2.4](https://github.com/libsdl-org/SDL_image/tree/release-3.2.4) plus the patches below, each its own
commit in this repository's history. Keep the fork thin: a patch is small and documented here. pp does not offer its
patches upstream under its current policy (pp-specs cpp-source-layout CS022, amended); each is kept so that it could
be offered if that changes.
When SDL is bumped, each patch is re-applied (or dropped, once upstream has it) and this list is updated.
Each changed SDL file also says so in one line under its licence header (`Changed by People Post (pp-cpp-sdl): …`),
as SDL's zlib licence asks of altered sources; the bundled `tiny_jpeg.h` (public domain) and `miniz.h` (Unlicense) ask
for no such line and keep SDL_image's copy as it came apart from the patches below. SDL_image's `external/`,
`VisualC/` and `Xcode/` are left out of this copy (`UPSTREAM.json`).

The patches are grouped by concern. Each concern keeps its own list and its own checks; a change to the core and
platform layer is reviewed for both other concerns.

## UI: windows, video, input, OpenGL

| Patch | Files | Commit | Upstream could take it |
| --- | --- | --- | --- |
| The macOS Pinyin IME no longer swallows backspace: `unmarkText` returns early when nothing is being composed. | `sdl3/src/video/cocoa/SDL_cocoakeyboard.m` | 0c1ad8d | yes |
| iOS sends the `UITextField`'s marked text as `SDL_EVENT_TEXT_EDITING` (caret and length in UTF-32 characters, like Cocoa), and an empty one when the composition ends, before any committed text; `resetTextState` clears it (`sendMarkedText`, `hasMarkedText`). | `sdl3/src/video/uikit/SDL_uikitviewcontroller.m` | f00f4f8 | yes |
| SDL_image's JPEG encoder (tiny_jpeg) widens a code to 32 bits before shifting it into the bit buffer; shifting the int-promoted `uint16_t` overflowed (UBSan shift-base) on every save. | `sdl3_image/src/tiny_jpeg.h` | df50c3f | yes |
| SDL_image's PNG encoder (miniz) forms no `NULL + 0` when a flush arrives without input (UBSan pointer-overflow); later upstream miniz does the same. | `sdl3_image/src/miniz.h` | cb99a26 | yes (SDL_image's copy) |

Checks: CI compiles every platform (Linux, Windows, macOS, Android, iOS). The IME behaviour is checked by hand on a
Mac and an iPhone with the Pinyin keyboard. `pp_sdl_test` saves JPEG and PNG and reads them back, under ASan and UBSan
in CI's sanitizers job.

## Media: camera and audio

| Patch | Files | Commit | Upstream could take it |
| --- | --- | --- | --- |
| CoreMedia format and in-range frame-rate negotiation; `activeFormat` and frame durations applied together on iOS; `SDL.camera.coremedia.min_frame_ns` / `max_frame_ns` properties. | `sdl3/src/camera/coremedia/SDL_camera_coremedia.m` | 316c33b | — |
| Bounded iOS rear-camera zoom with progress feedback (`SDL.camera.coremedia.zoom_*` properties). | `sdl3/src/camera/coremedia/SDL_camera_coremedia.m` | 094235b | — |
| The camera still opens when a frame duration is rejected (logged; the properties show the applied rate). | `sdl3/src/camera/coremedia/SDL_camera_coremedia.m` | 82655c6 | — |
| Closing a camera waits for the frame in progress, and nothing is touched after destroy, on backends with their own callback thread (CoreMedia, Android, Emscripten); others keep upstream's locking. | `sdl3/src/camera/SDL_camera.c`, `SDL_syscamera.h`, `coremedia/SDL_camera_coremedia.m`, `android/SDL_camera_android.c` | 4eee0b8, 0e762f1 | yes |
| Linux ALSA: the ordered channel-map match compares the channel count's positions only; it read one past both maps (an ASan heap-buffer-overflow) and installed a fully matching fixed or paired map only by chance. | `sdl3/src/audio/alsa/SDL_alsa_audio.c` | fbe6071 | yes |
| Linux ALSA: an open frees its channel-map queries on success and when the channel-map step fails (every successful open leaked them, LeakSanitizer), and shutdown frees each hotplug device's id as the other removals do. | `sdl3/src/audio/alsa/SDL_alsa_audio.c` | 28ea2e2 | yes |
| iOS: a closing device no longer counts as open when the audio session is updated, so the session deactivates after the last SDL device closes (it stayed active). | `sdl3/src/audio/coreaudio/SDL_coreaudio.m` | 4ecb481 | yes |
| iOS: `PP_SDL_HINT_AUDIO_SESSION_MANAGED_BY_APP` ("1": SDL never sets the AVAudioSession's category, options, preferred sample rate or active state; it keeps its interruption listeners), for an app that manages the session itself, e.g. beside a non-SDL voice-processing call, whose microphone an SDL stream's Playback category took. | `sdl3/src/audio/coreaudio/SDL_coreaudio.m`, `sdl3/include/SDL3/SDL_hints.h` | a3813ac | the problem yes; the pp-named hint, not as is |

**Take the two audio-session patches together with the hint.** Before the first one, a closing device still counted as
open, and that accident kept SDL from ever deactivating the session. An app that runs its own audio beside SDL's (a
voice-processing call) relied on it without knowing: with the count fixed and `PP_SDL_HINT_AUDIO_SESSION_MANAGED_BY_APP`
unset, an SDL stream that closes during the call (a ringtone, a ringback) calls `setActive:NO` under the call and stops
its I/O. Such an app moves to this release only together with setting the hint; an app whose only audio is SDL's is
unaffected.

Camera details, lock order and how to stress it: [COREMEDIA_CAMERA.md](COREMEDIA_CAMERA.md). Checks: CI compiles every
platform; camera open/close stress, frame-time and audio-session checks run on devices.


## Core and platform layer: init, events, threads, the Android activity, the iOS and macOS lifecycle

| Patch | Files | Commit | Upstream could take it |
| --- | --- | --- | --- |
| Memory streams form no `NULL + 0` on an empty stream (`SDL_IOFromDynamicMem` before its first write): `mem_seek` works in offsets and clamps before forming a pointer, and `mem_io` returns early for zero bytes (UBSan pointer-overflow). | `sdl3/src/io/SDL_iostream.c` | bfa7969 | yes |

SDL 3.4.16 itself was taken for the iOS UIScene lifecycle. Checks: `pp_sdl_test` writes and reads memory streams under
ASan and UBSan in CI.
