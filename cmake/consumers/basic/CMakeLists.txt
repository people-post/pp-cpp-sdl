# A minimal project that adds pp-cpp-sdl the documented way (docs/BUILD.md) and changes two defaults first, as a project
# outside pp would (pp-specs cpp-source-layout CS015, CS019): SDL's 2D renderer on, the camera off. CI configures,
# builds and runs it.
#
#   cmake -S cmake/consumers/basic -B build-consumer [-DPP_CPP_SDL_DIR=<checkout>]

cmake_minimum_required(VERSION 3.24)
project(pp_sdl_consumer LANGUAGES C CXX)

set(SDL_RENDER ON)
set(SDL_CAMERA OFF)

get_filename_component(_default_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
set(PP_CPP_SDL_DIR "${_default_dir}" CACHE PATH "The pp-cpp-sdl checkout to add")
add_subdirectory("${PP_CPP_SDL_DIR}" pp-cpp-sdl)

if(TARGET pp_sdl_test)
  message(FATAL_ERROR "pp-cpp-sdl added its tests inside another project's build")
endif()

add_executable(pp_sdl_consumer main.c)
target_link_libraries(pp_sdl_consumer PRIVATE SDL3::SDL3)
