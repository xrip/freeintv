cmake_minimum_required(VERSION 3.22)
project(FreeIntv C)

set(CMAKE_C_STANDARD 23)

include_directories(src src/freeintv/)

# INCLUDE FILES THAT SHOULD BE COMPILED:
file(GLOB_RECURSE SRC "src/freeintv/*")

message(STATUS "Add source files:")
foreach (SRC_FILE IN LISTS SRC)
    message(STATUS "${SRC_FILE}")
endforeach ()
message(STATUS "")


add_executable(freeintv
        src/win32_main.c
        ${SRC}
)

target_link_libraries(freeintv winmm)
