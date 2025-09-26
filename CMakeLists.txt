cmake_minimum_required(VERSION 3.16)
project(AirportVisuals C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Use pkg-config to find GTK3 and Cairo
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
pkg_check_modules(CAIRO REQUIRED cairo)

add_executable(AirportVisuals
    main.c
    drawing.c
    parser.c
    airport.h
    drawing.h
    parser.h
    staticDrawing.c
    staticDrawing.h
)

target_include_directories(AirportVisuals PRIVATE
    ${GTK3_INCLUDE_DIRS}
    ${CAIRO_INCLUDE_DIRS}
)

target_link_libraries(AirportVisuals PRIVATE
    ${GTK3_LINK_LIBRARIES}
    ${CAIRO_LINK_LIBRARIES}
    m
)


# Silence some Apple linker warnings about rpaths
target_link_options(AirportVisuals PRIVATE ${GTK3_LDFLAGS_OTHER} ${CAIRO_LDFLAGS_OTHER})

# Helpful warnings
if (CMAKE_C_COMPILER_ID MATCHES "Clang|AppleClang|GNU")
  target_compile_options(AirportVisuals PRIVATE -Wall -Wextra -Wno-deprecated-declarations)
endif()
