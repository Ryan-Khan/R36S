cmake_minimum_required(VERSION 3.20)
project(ryanos-shell LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_path(SDL3_INC SDL3/SDL.h REQUIRED)
find_library(SDL3_LIB SDL3 REQUIRED)
find_library(SDL3_TTF_LIB SDL3_ttf REQUIRED)
find_library(Z_LIB z REQUIRED)

add_executable(ryanos
    src/main.cpp
    src/catalog.cpp
    src/sys.cpp
    src/geom.cpp
    src/gfx.cpp
    src/ui.cpp
)

target_include_directories(ryanos PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
    ${SDL3_INC}
)

target_compile_options(ryanos PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(ryanos PRIVATE ${SDL3_TTF_LIB} ${SDL3_LIB} ${Z_LIB} m)
