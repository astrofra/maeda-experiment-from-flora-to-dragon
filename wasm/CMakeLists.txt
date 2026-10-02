cmake_minimum_required(VERSION 3.24)
project(flora_wasm LANGUAGES CXX)
if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Configure through emcmake, or use ../build-wasm.sh")
endif()
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(faithful "${CMAKE_CURRENT_SOURCE_DIR}/../native-cpp-faithful")
set(resources "${CMAKE_CURRENT_SOURCE_DIR}/../native-sdl2")
# Compile the same recovered classes as native-cpp-faithful. The older native
# port supplies only the unchanged resource loader and vendored STB decoder.
add_executable(flora src/main.cpp
    "${faithful}/src/cal2.cpp" "${faithful}/src/cal2panel.cpp"
    "${faithful}/src/IdlePanel.cpp" "${faithful}/src/Ctm.cpp"
    "${faithful}/src/efloat.cpp" "${faithful}/src/eint.cpp" "${faithful}/src/host.cpp"
    "${resources}/src/assets.cpp" "${resources}/src/stb_image.cpp")
target_include_directories(flora PRIVATE "${faithful}/src" "${resources}/src")
target_include_directories(flora SYSTEM PRIVATE "${resources}/vendor/stb")
target_compile_definitions(flora PRIVATE SDL_MAIN_HANDLED)
target_compile_options(flora PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off
    -sUSE_SDL=2 -fexceptions)
target_link_options(flora PRIVATE
    -sUSE_SDL=2 -fexceptions -sMODULARIZE=1 -sEXPORT_ES6=1
    -sEXPORT_NAME=createFlora -sENVIRONMENT=web -sALLOW_MEMORY_GROWTH=1
    -sFORCE_FILESYSTEM=1 "-sEXPORTED_RUNTIME_METHODS=['FS']")
set_target_properties(flora PROPERTIES SUFFIX ".js")
