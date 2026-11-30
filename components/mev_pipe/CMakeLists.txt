cmake_minimum_required(VERSION 3.20 FATAL_ERROR)

project(mev_pipe VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_library( mev_pipe
  STATIC
  mev_pipe.h
  mev_pipe.cpp
)


target_include_directories( mev_pipe
  PUBLIC
  .
  ../dump_parser
)

add_executable( test_mev_pipe
  test/main_test.cpp
)

target_include_directories( test_mev_pipe
  PUBLIC
  .
)

target_link_directories( test_mev_pipe
  PUBLIC
  build
  ../dump_parser/build/$<CONFIG>/$<CONFIG>
)

target_link_libraries( test_mev_pipe
  PUBLIC
  mev_pipe
  dump_parser
)