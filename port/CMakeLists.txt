# The Windows build of the game (docs/PORT.md). Use tools/port/build.sh.
#
# windows: the program for players, with SDL. linux: the same code without a window, for tests.
# The matching build does not use this file.
cmake_minimum_required(VERSION 3.20...3.28)
project(unholy-war C ASM)
set_property(GLOBAL PROPERTY RULE_MESSAGES OFF)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The game needs a 32-bit program. Use tools/port/build.sh.")
endif()
if(WIN32)
    set(SYSTEM windows)
else()
    set(SYSTEM linux)
endif()

# The port's own files. Each belongs to one area, listed in docs/PORT.md.
file(GLOB SIZE_CHECKS CONFIGURE_DEPENDS struct_sizes_*.c)
file(GLOB PORT_SOURCES CONFIGURE_DEPENDS *.c)
list(REMOVE_ITEM PORT_SOURCES ${SIZE_CHECKS})
if(WIN32)
    list(FILTER PORT_SOURCES EXCLUDE REGEX "/(host|render)_none\\.c$")
else()
    list(FILTER PORT_SOURCES EXCLUDE REGEX "/(host_sdl|render_gl)\\.c$")
endif()

# The game's variables at their original addresses
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS ${ROOT}/src/cerberus/*.c)
file(GLOB_RECURSE GAME_HEADERS CONFIGURE_DEPENDS ${ROOT}/include/*.h)
set(SYMBOLS ${CMAKE_CURRENT_BINARY_DIR}/symbols.s)
add_custom_command(
    OUTPUT ${SYMBOLS}
    COMMAND ${Python3_EXECUTABLE} ${ROOT}/tools/port/symbols.py ${SYSTEM} ${SYMBOLS}
    DEPENDS ${ROOT}/tools/port/symbols.py ${PORT_SOURCES} ${ROOT}/config/cerberus/symbols.game.txt
            ${ROOT}/config/cerberus/symbols.sdk.txt ${GAME_SOURCES} ${GAME_HEADERS})
set_source_files_properties(${SYMBOLS} PROPERTIES LANGUAGE ASM)

# The game's own source, in the C of its time. Its warnings are for the clean-up (DECOMP-300).
option(GAME_WARNINGS "Show the compiler's warnings about the game's source" OFF)
add_library(game OBJECT ${GAME_SOURCES})
target_compile_options(game PRIVATE -std=gnu89 -O1 -fcommon $<IF:$<BOOL:${GAME_WARNINGS}>,-Wall,-w>)
set_source_files_properties(${ROOT}/src/cerberus/main_loop.c
    PROPERTIES COMPILE_DEFINITIONS main=GameMain)
target_sources(game PRIVATE ${SIZE_CHECKS})

add_executable(unholy-war ${PORT_SOURCES} ${SYMBOLS} $<TARGET_OBJECTS:game>)
target_compile_options(unholy-war PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11 -O2 -Wall -Wno-builtin-declaration-mismatch>)

foreach(target game unholy-war)
    target_compile_definitions(${target} PRIVATE PORT NON_MATCHING)
    target_include_directories(${target} PRIVATE ${ROOT}/include ${ROOT}/include/cerberus ${ROOT}/port)
    # What the game's code takes for granted: numbers that wrap around, and memory seen as several types.
    target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:C>:-g -fwrapv -fno-strict-aliasing
        -fno-delete-null-pointer-checks -fno-stack-protector>)
endforeach()

if(WIN32)
    enable_language(RC)
    target_sources(unholy-war PRIVATE unholy-war.rc)

    include(FetchContent)
    FetchContent_Declare(sdl
        URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.14/SDL3-devel-3.4.14-mingw.tar.gz
        URL_HASH SHA256=daad6044f75689ea5edb34eed0cc6dccac85246a3f469714d46da3a178ea7edc)
    FetchContent_MakeAvailable(sdl)
    set(SDL ${sdl_SOURCE_DIR}/i686-w64-mingw32)
    target_include_directories(unholy-war SYSTEM PRIVATE ${SDL}/include)
    # The program must be able to use addresses from 0x80000000 on, and stay out of their way itself.
    target_link_options(unholy-war PRIVATE -static-libgcc -Wl,--large-address-aware
        -Wl,--disable-dynamicbase)
    target_link_libraries(unholy-war PRIVATE ${SDL}/lib/libSDL3.dll.a)
    add_custom_command(TARGET unholy-war POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SDL}/bin/SDL3.dll $<TARGET_FILE_DIR:unholy-war>)
else()
    target_compile_options(game PRIVATE -fno-pie)
    target_compile_options(unholy-war PRIVATE -fno-pie)
    target_link_options(unholy-war PRIVATE -no-pie)
    target_link_libraries(unholy-war PRIVATE m)
endif()
