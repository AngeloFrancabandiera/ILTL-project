cmake_minimum_required(VERSION 3.20 FATAL_ERROR)

project(ILTL VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


set( IMGUI_VERSION 1.93.0)

set( DUMP_PARSER_PATH ../components/dump_parser)
set( SDL_BASE_PATH ../components/SDL3-3.4.18)
set( IMGUI_BASE_PATH ../components/imgui-${IMGUI_VERSION})
set( IMGUI_BUILD_PATH ../components/imgui_build_$<CONFIG>)

add_executable( ILTL
  src/main.cpp
  src/timeline.cpp
  src/sdl_bridge.cpp
)

target_include_directories( ILTL
  PUBLIC
  ${DUMP_PARSER_PATH}
  ${SDL_BASE_PATH}/include
  ${IMGUI_BASE_PATH}
  ${IMGUI_BASE_PATH}/misc
  ${IMGUI_BASE_PATH}/backends
)


target_link_directories( ILTL PRIVATE
    ${IMGUI_BUILD_PATH}
    ${IMGUI_BUILD_PATH}/${CMAKE_BUILD_TYPE}
    ${SDL_BASE_PATH}/lib/x64
    ${DUMP_PARSER_PATH}/build/${CMAKE_BUILD_TYPE}
)

target_link_libraries( ILTL PRIVATE
    imgui
    SDL3
    dump_parser
)
