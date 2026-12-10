cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sprinkler)

# One folder per component under src/. Add a component's sources here when it is built.
target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_sources(app PRIVATE
  src/app/main.cpp
  src/leds/Led.cpp
  src/leds/LedBlinker.cpp
  src/wifi/AccessPoint.cpp
  src/webserver/WebServer.cpp
  src/webserver/BoardInfo.cpp
  src/webserver/c_api.cpp
  src/webserver/http_service.c   # C only: Zephyr's HTTP_SERVICE_DEFINE macros are not C++ safe
)

# Frontend: webui/dist (scripts/webui-build.sh); falls back to a tiny page if not built.
set(web_dir ${CMAKE_CURRENT_SOURCE_DIR}/webui/dist)
if(NOT EXISTS ${web_dir}/index.html)
  message(WARNING "webui/dist not built (run scripts/webui-build.sh): embedding webui/fallback")
  set(web_dir ${CMAKE_CURRENT_SOURCE_DIR}/webui/fallback)
endif()
foreach(f index.html app.js app.css)
  generate_inc_file_for_target(app ${web_dir}/${f}
    ${ZEPHYR_BINARY_DIR}/include/generated/${f}.gz.inc --gzip)
endforeach()
zephyr_linker_sources(SECTIONS src/webserver/sections-rom.ld)
