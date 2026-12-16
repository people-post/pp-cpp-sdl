cmake_minimum_required(VERSION 3.24)
project(pp-cpp-sdl VERSION 1.1.2 LANGUAGES C CXX)

# pp's SDL: SDL3 and SDL3_image with pp's patches (docs/PATCHES.md), as one library (pp-specs cpp-source-layout CS022).
# Targets: SDL3::SDL3 and SDL3_image::SDL3_image, static. Every SDL setting below is a default a consumer may set
# first (CS015); a subsystem pp does not use is off. Another SDL3 in the same build is refused: it would lack the
# patches.

# Tests are this repository's own CI's: on as the top-level project, off inside another project's build (CS014).
option(PP_SDL_BUILD_TESTS "Build pp-cpp-sdl's tests" ${PROJECT_IS_TOP_LEVEL})

set(_pp_sdl_dir "${CMAKE_CURRENT_SOURCE_DIR}/sdl3")
set(_pp_sdl_image_dir "${CMAKE_CURRENT_SOURCE_DIR}/sdl3_image")

# An SDL3 already in the build: this tree's (added once already) is reused; any other is refused.
foreach(_target SDL3-static SDL3-shared SDL3)
  if(TARGET ${_target})
    get_target_property(_src ${_target} SOURCE_DIR)
    cmake_path(IS_PREFIX _pp_sdl_dir "${_src}" NORMALIZE _ours)
    if(NOT _ours)
      message(FATAL_ERROR "pp-cpp-sdl: the build already has an SDL3 (${_target}, from ${_src}). pp's SDL carries "
                          "patches (docs/PATCHES.md); add pp-cpp-sdl instead of another SDL3, and set SDL's options "
                          "before adding it.")
    endif()
    return()
  endif()
endforeach()

# The libraries' own options are plain variables here (their option() and set(CACHE) honour them), set only when the
# consumer has not set them.
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)
macro(pp_sdl_default name value)
  if(NOT DEFINED ${name})
    set(${name} ${value})
  endif()
endmacro()

set(_pp_sdl_ios FALSE)
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
  set(_pp_sdl_ios TRUE)
endif()
set(_pp_sdl_desktop_unix FALSE)
if(UNIX AND NOT APPLE AND NOT ANDROID)
  set(_pp_sdl_desktop_unix TRUE)
endif()

# Platform layer: a static library, no console-only build, no SDL tests.
pp_sdl_default(SDL_SHARED OFF)
pp_sdl_default(SDL_STATIC ON)
pp_sdl_default(SDL_TEST_LIBRARY OFF)
pp_sdl_default(SDL_TESTS OFF)
pp_sdl_default(SDL_UNIX_CONSOLE_BUILD OFF)
# Desktop Linux: D-Bus gives the portal file dialog, which prefills a save name (the zenity fallback does not).
if(_pp_sdl_desktop_unix)
  pp_sdl_default(SDL_DBUS ON)
else()
  pp_sdl_default(SDL_DBUS OFF)
endif()
pp_sdl_default(SDL_IBUS OFF)
pp_sdl_default(SDL_LIBUDEV OFF)
pp_sdl_default(SDL_LIBURING OFF)
pp_sdl_default(SDL_DIALOG ON)
if(ANDROID)
  pp_sdl_default(SDL_HIDAPI ON)
else()
  pp_sdl_default(SDL_HIDAPI OFF)
endif()

# UI: windows, input and OpenGL (desktop GL; OpenGL ES on phones); X11 on Linux, Wayland off unless asked for. No 2D
# renderer, GPU or Vulkan.
if(ANDROID OR _pp_sdl_ios)
  pp_sdl_default(SDL_OPENGL OFF)
  pp_sdl_default(SDL_OPENGLES ON)
  pp_sdl_default(SDL_X11 OFF)
elseif(_pp_sdl_desktop_unix)
  pp_sdl_default(SDL_OPENGL ON)
  pp_sdl_default(SDL_OPENGLES OFF)
  pp_sdl_default(SDL_X11 ON)
  # Optional X11 extensions: SDL treats their missing headers as fatal.
  pp_sdl_default(SDL_X11_XSCRNSAVER OFF)
  pp_sdl_default(SDL_X11_XTEST OFF)
endif()
pp_sdl_default(SDL_WAYLAND OFF)
pp_sdl_default(SDL_RENDER OFF)
pp_sdl_default(SDL_GPU OFF)
pp_sdl_default(SDL_VULKAN OFF)

# Media: camera and audio (PulseAudio and ALSA on Linux, no PipeWire).
pp_sdl_default(SDL_CAMERA ON)
pp_sdl_default(SDL_AUDIO ON)
pp_sdl_default(SDL_PIPEWIRE OFF)
if(_pp_sdl_desktop_unix)
  pp_sdl_default(SDL_PULSEAUDIO ON)
  pp_sdl_default(SDL_ALSA ON)
endif()

# Not used by pp: game controllers, haptics, sensors.
pp_sdl_default(SDL_JOYSTICK OFF)
pp_sdl_default(SDL_HAPTIC OFF)
pp_sdl_default(SDL_SENSOR OFF)

if(_pp_sdl_desktop_unix AND SDL_X11 AND NOT EXISTS "/usr/include/X11/Xlib.h")
  message(FATAL_ERROR "pp-cpp-sdl: SDL_X11 is on, but the X11 development headers are missing.\n"
                      "  Debian/Ubuntu: sudo apt install libx11-dev libxext-dev libxcursor-dev libxinerama-dev "
                      "libxi-dev libxrandr-dev libxfixes-dev\n  Or set SDL_X11 OFF (and another video driver on).")
endif()
if(_pp_sdl_desktop_unix AND SDL_OPENGL AND NOT EXISTS "/usr/include/GL/gl.h")
  message(FATAL_ERROR "pp-cpp-sdl: SDL_OPENGL is on, but the OpenGL development headers are missing.\n"
                      "  Debian/Ubuntu: sudo apt install libgl-dev")
endif()

add_subdirectory("${_pp_sdl_dir}" "${CMAKE_CURRENT_BINARY_DIR}/sdl3" EXCLUDE_FROM_ALL)

if(NOT TARGET SDL3::SDL3)
  if(TARGET SDL3-static)
    add_library(SDL3::SDL3 ALIAS SDL3-static)
  elseif(TARGET SDL3-shared)
    add_library(SDL3::SDL3 ALIAS SDL3-shared)
  endif()
endif()
if(_pp_sdl_ios)
  if(TARGET SDL3-static)
    target_link_libraries(SDL3-static PUBLIC "$<LINK_LIBRARY:FRAMEWORK,GameController>")
  elseif(TARGET SDL3-shared)
    target_link_libraries(SDL3-shared PUBLIC "$<LINK_LIBRARY:FRAMEWORK,GameController>")
  endif()
endif()

# SDL3_image: stb for PNG and JPEG, and SDL_image's built-in formats. Static, like SDL3 (it picks the shared SDL3 when
# BUILD_SHARED_LIBS is on; set here, in this directory only).
set(BUILD_SHARED_LIBS OFF)
pp_sdl_default(SDLIMAGE_BACKEND_STB ON)
pp_sdl_default(SDLIMAGE_BACKEND_WIC OFF)
if(_pp_sdl_ios)
  pp_sdl_default(SDLIMAGE_BACKEND_IMAGEIO OFF)
endif()
# This copy of SDL_image leaves out upstream's external/ codecs (UPSTREAM.json): AVIF, JPEG XL, TIFF and WebP, and the
# libpng / libjpeg backends, are not available. A switch that asks for one stops here, by name.
foreach(_pp_sdl_off SDLIMAGE_AVIF SDLIMAGE_JXL SDLIMAGE_TIF SDLIMAGE_WEBP SDLIMAGE_VENDORED)
  if(DEFINED ${_pp_sdl_off} AND ${_pp_sdl_off})
    message(FATAL_ERROR "pp-cpp-sdl: ${_pp_sdl_off} is not available: this copy of SDL_image leaves out its external/ "
                        "codecs (AVIF, JPEG XL, TIFF, WebP, libpng, libjpeg; UPSTREAM.json). Leave it unset or OFF.")
  endif()
  set(${_pp_sdl_off} OFF)
endforeach()
if(DEFINED SDLIMAGE_BACKEND_STB AND NOT SDLIMAGE_BACKEND_STB)
  message(FATAL_ERROR "pp-cpp-sdl: SDLIMAGE_BACKEND_STB must stay ON: PNG and JPEG are read by stb_image, and the "
                      "libpng / libjpeg backends are left out of this copy of SDL_image (UPSTREAM.json).")
endif()
pp_sdl_default(SDLIMAGE_BMP ON)
pp_sdl_default(SDLIMAGE_JPG ON)
pp_sdl_default(SDLIMAGE_PNG ON)
pp_sdl_default(SDLIMAGE_INSTALL OFF)
pp_sdl_default(SDLIMAGE_SAMPLES OFF)
pp_sdl_default(SDLIMAGE_TESTS OFF)
add_subdirectory("${_pp_sdl_image_dir}" "${CMAKE_CURRENT_BINARY_DIR}/sdl3_image" EXCLUDE_FROM_ALL)

if(NOT TARGET SDL3_image::SDL3_image)
  foreach(_target SDL3_image-static SDL3_image-shared)
    if(TARGET ${_target})
      add_library(SDL3_image::SDL3_image ALIAS ${_target})
      break()
    endif()
  endforeach()
endif()
foreach(_target SDL3::SDL3 SDL3_image::SDL3_image)
  if(NOT TARGET ${_target})
    message(FATAL_ERROR "pp-cpp-sdl: SDL did not define ${_target}")
  endif()
endforeach()

if(PP_SDL_BUILD_TESTS)
  enable_testing()
  add_executable(pp_sdl_test tests/sdl_test.c)
  target_link_libraries(pp_sdl_test PRIVATE SDL3_image::SDL3_image SDL3::SDL3)
  add_test(NAME pp_sdl_test COMMAND pp_sdl_test)
  set_tests_properties(pp_sdl_test PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy")
endif()
