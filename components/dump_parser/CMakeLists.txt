cmake_minimum_required(VERSION 3.20 FATAL_ERROR)

project(dump_parser VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_library( dump_parser
  STATIC
  log_types.h
  parser.h
  parser.cpp
)


target_include_directories( dump_parser
  PUBLIC
  .
)

add_executable( test_dump_parser
  test/main_test.cpp
)

target_include_directories( test_dump_parser
  PUBLIC
  .
)

target_link_directories( test_dump_parser
  PUBLIC
  build
)

target_link_libraries( test_dump_parser
  PUBLIC
  dump_parser
)
