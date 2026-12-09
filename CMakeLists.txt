cmake_minimum_required(VERSION 3.16)
project(notoryx_m9 LANGUAGES CXX)

# Host build: compiles every hardware independent component and runs the
# test suite on a normal computer. The ESP32-S3 firmware is built with
# PlatformIO (see platformio.ini); files under src/esp32 are device only.

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(M9_EDITION_PRO "Build the host library as the Pro edition" OFF)

add_library(m9core STATIC
  src/app/controller.cpp
  src/gfx/framebuffer.cpp
  src/storage/codec.cpp
  src/storage/contact_store.cpp
  src/ui/font5x7.cpp
  src/ui/home_screen.cpp
)
target_include_directories(m9core PUBLIC include)
if(M9_EDITION_PRO)
  target_compile_definitions(m9core PUBLIC NOTORYX_EDITION_PRO=1)
endif()

if(MSVC)
  target_compile_options(m9core PRIVATE /W4 /WX)
else()
  target_compile_options(m9core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()
file(GLOB M9_TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)
add_executable(m9_tests ${M9_TEST_SOURCES})
target_link_libraries(m9_tests PRIVATE m9core)
if(NOT MSVC)
  target_compile_options(m9_tests PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME m9_tests COMMAND m9_tests)
