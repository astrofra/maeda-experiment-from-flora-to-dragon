cmake_minimum_required(VERSION 3.24)
project(flora_wasm LANGUAGES CXX)
if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Configure through emcmake, or use ../build-wasm.sh")
endif()
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(native "${CMAKE_CURRENT_SOURCE_DIR}/../native-sdl2")
add_executable(flora src/main.cpp
    "${native}/src/flora.cpp" "${native}/src/assets.cpp" "${native}/src/stb_image.cpp")
target_include_directories(flora PRIVATE "${native}/src")
target_include_directories(flora SYSTEM PRIVATE "${native}/vendor/stb")
target_compile_definitions(flora PRIVATE SDL_MAIN_HANDLED)
target_compile_options(flora PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off
    -sUSE_SDL=2 -fexceptions)
target_link_options(flora PRIVATE
    -sUSE_SDL=2 -fexceptions -sMODULARIZE=1 -sEXPORT_ES6=1
    -sEXPORT_NAME=createFlora -sENVIRONMENT=web -sALLOW_MEMORY_GROWTH=1
    -sFORCE_FILESYSTEM=1 "-sEXPORTED_RUNTIME_METHODS=['FS']")
set_target_properties(flora PROPERTIES SUFFIX ".js")
