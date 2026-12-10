cmake_minimum_required(VERSION 3.20.0)
set(root ${CMAKE_CURRENT_SOURCE_DIR}/../../..)
set(ENV{SPRINKLER_CODE_DIR} ${root}/code)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(unit_webserver)

target_include_directories(app PRIVATE ${root}/code/src)
target_sources(app PRIVATE
  src/test_board_info.cpp
  ${root}/code/src/webserver/BoardInfo.cpp)
