cmake_minimum_required(VERSION 3.16)

project(Clawmark LANGUAGES CXX)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_mixer REQUIRED)

file(GLOB GENERATED_SOURCES "generated/*.cpp" "generated/sprites/*.cpp")
set_source_files_properties(${GENERATED_SOURCES} PROPERTIES COMPILE_OPTIONS "-O1;-g0")

add_executable(Clawmark
    src/main.cpp
    src/Globals.cpp
    src/render/Collision.cpp
    src/render/SvgRasterizer.cpp
    src/Runtime.cpp
    src/Sequencer.cpp
    src/Sprite.cpp
    src/Target.cpp
    src/platform/sdl/SDLPlatform.cpp

    ${GENERATED_SOURCES}  # Your project!
)

target_link_libraries(Clawmark PRIVATE SDL2::SDL2 SDL2_image::SDL2_image SDL2_mixer::SDL2_mixer)
target_include_directories(Clawmark PRIVATE src/ include/)