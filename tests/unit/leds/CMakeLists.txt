cmake_minimum_required(VERSION 3.20.0)
set(root ${CMAKE_CURRENT_SOURCE_DIR}/../../..)
set(DTC_OVERLAY_FILE ${root}/code/boards/native_sim_native_64.overlay)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(unit_leds)

target_include_directories(app PRIVATE ${root}/code/src)
target_sources(app PRIVATE
  src/test_led.cpp
  src/test_led_blinker.cpp
  ${root}/code/src/leds/Led.cpp
  ${root}/code/src/leds/LedBlinker.cpp)
