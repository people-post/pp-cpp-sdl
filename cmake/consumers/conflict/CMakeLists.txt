# A project that has another SDL3 already: adding pp-cpp-sdl must stop the configure (docs/BUILD.md). CI expects this
# configure to fail with pp-cpp-sdl's message.

cmake_minimum_required(VERSION 3.24)
project(pp_sdl_conflict LANGUAGES C CXX)

add_library(SDL3-static INTERFACE)

get_filename_component(_default_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
set(PP_CPP_SDL_DIR "${_default_dir}" CACHE PATH "The pp-cpp-sdl checkout to add")
add_subdirectory("${PP_CPP_SDL_DIR}" pp-cpp-sdl)
