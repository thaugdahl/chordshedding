cmake_minimum_required(VERSION 3.20)
project(PianoTools CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED CONFIG)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PORTMIDI REQUIRED portmidi)

include(FetchContent)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.9b
)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)
target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC SDL3::SDL3)

add_executable(pianotools
    src/main.cpp
)

target_include_directories(pianotools PUBLIC ${PROJECT_SOURCE_DIR}/includes)

target_include_directories(pianotools PRIVATE
    ${PORTMIDI_INCLUDE_DIRS}
)

target_link_libraries(pianotools PRIVATE
    SDL3::SDL3
    ${PORTMIDI_LIBRARIES}
    imgui
)

target_compile_options(pianotools PRIVATE
    ${PORTMIDI_CFLAGS_OTHER}
)
