cmake_minimum_required(VERSION 3.14)
project(MusicCatalog LANGUAGES C CXX)

# Стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MUSIC_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# SQLite: исходник в third_party/sqlite или установленная библиотека
if(EXISTS ${CMAKE_SOURCE_DIR}/third_party/sqlite/sqlite3.c)
    add_library(sqlite3 STATIC third_party/sqlite/sqlite3.c)
    target_include_directories(sqlite3 PUBLIC third_party/sqlite)
    set(SQLITE_TARGET sqlite3)
else()
    find_package(SQLite3 REQUIRED)
    set(SQLITE_TARGET SQLite::SQLite3)
endif()

# Библиотека с логикой
add_library(music_lib STATIC
    src/util.cpp src/playable.cpp src/artist.cpp src/track.cpp
    src/album.cpp src/playlist.cpp src/catalog.cpp src/storage.cpp src/demo.cpp
    src/sqlite_storage.cpp)
target_include_directories(music_lib PUBLIC src)
target_link_libraries(music_lib PUBLIC ${SQLITE_TARGET})

# Предупреждения компилятора
if(MSVC)
    target_compile_options(music_lib PUBLIC /W4 /utf-8)
    if(MUSIC_WARNINGS_AS_ERRORS)
        target_compile_options(music_lib PUBLIC /WX)
    endif()
else()
    target_compile_options(music_lib PUBLIC -Wall -Wextra -Wconversion -Wpedantic)
    if(MUSIC_WARNINGS_AS_ERRORS)
        target_compile_options(music_lib PUBLIC -Werror)
    endif()
endif()

# Программа с меню
add_executable(music_catalog src/main.cpp)
target_link_libraries(music_catalog PRIVATE music_lib)

# Окно на Qt (собирается, если Qt установлен)
find_package(Qt6 QUIET COMPONENTS Widgets)
if(Qt6_FOUND)
    add_executable(music_gui WIN32 src/gui/gui_main.cpp src/gui/main_window.cpp)
    target_link_libraries(music_gui PRIVATE music_lib Qt6::Widgets)
else()
    message(STATUS "Qt6 not found: music_gui will not be built")
endif()

# Тесты
enable_testing()
add_executable(music_tests tests/test_main.cpp)
target_link_libraries(music_tests PRIVATE music_lib)
add_test(NAME music_tests COMMAND music_tests)
