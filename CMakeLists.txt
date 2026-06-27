cmake_minimum_required(VERSION 3.14)
project(floorcontrol LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra)

# --- Biblioteka czystej logiki (bez I/O) ---
add_library(floorcontrol_lib STATIC
    src/FloorControl.cpp
)
target_include_directories(floorcontrol_lib PUBLIC src)

# --- Aplikacja CLI ---
add_executable(floorcontrol
    app/main.cpp
    app/CommandParser.cpp
)
target_include_directories(floorcontrol PRIVATE app)
target_link_libraries(floorcontrol PRIVATE floorcontrol_lib)

# --- Testy ---
enable_testing()
add_subdirectory(tests)
