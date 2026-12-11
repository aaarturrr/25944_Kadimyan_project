cmake_minimum_required(VERSION 3.14)
project(MusicCatalog LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MUSIC_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

add_library(music_lib STATIC
    src/util.cpp
    src/playable.cpp
    src/artist.cpp
    src/track.cpp)
target_include_directories(music_lib PUBLIC src)

if(MSVC)
    target_compile_options(music_lib PUBLIC /W4)
    if(MUSIC_WARNINGS_AS_ERRORS)
        target_compile_options(music_lib PUBLIC /WX)
    endif()
else()
    target_compile_options(music_lib PUBLIC -Wall -Wextra -Wconversion -Wpedantic)
    if(MUSIC_WARNINGS_AS_ERRORS)
        target_compile_options(music_lib PUBLIC -Werror)
    endif()
endif()
