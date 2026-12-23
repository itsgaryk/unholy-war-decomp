# The tool that compares the port with the original's code (README.md). Use tools/reference/build.sh.
# It is the port's Linux program with another main, another host, and the interpreter.
cmake_minimum_required(VERSION 3.20...3.28)
project(reference C ASM)

set(PORT ${CMAKE_CURRENT_SOURCE_DIR}/../../port)
add_subdirectory(${PORT} port)

file(GLOB SOURCES CONFIGURE_DEPENDS *.c)
get_target_property(PORT_SOURCES unholy-war SOURCES)
list(FILTER PORT_SOURCES EXCLUDE REGEX "/(host_none|gte)\\.c$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "symbols\\.s$|TARGET_OBJECTS")
set(SYMBOLS ${CMAKE_CURRENT_BINARY_DIR}/port/symbols.s)
set_source_files_properties(${SYMBOLS} PROPERTIES GENERATED TRUE LANGUAGE ASM)
set_source_files_properties(${PORT}/main.c PROPERTIES COMPILE_DEFINITIONS "main=PortMain")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(TABLES ${CMAKE_CURRENT_BINARY_DIR}/tables.c)
add_custom_command(
    OUTPUT ${TABLES}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tables.py $<TARGET_FILE:unholy-war> ${TABLES}
    DEPENDS tables.py unholy-war ${CMAKE_CURRENT_SOURCE_DIR}/../../config/cerberus/symbols.game.txt
            ${CMAKE_CURRENT_SOURCE_DIR}/../../config/cerberus/symbols.sdk.txt)

add_executable(reference ${SOURCES} ${TABLES} ${PORT_SOURCES} ${SYMBOLS} $<TARGET_OBJECTS:game>)
add_dependencies(reference unholy-war)
target_compile_definitions(reference PRIVATE PORT NON_MATCHING)
target_include_directories(reference PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PORT} ${PORT}/../include
    ${PORT}/../include/cerberus)
target_compile_options(reference PRIVATE $<$<COMPILE_LANGUAGE:C>:-std=gnu11 -O2 -g -Wall -fwrapv
    -Wno-builtin-declaration-mismatch -fno-strict-aliasing -fno-delete-null-pointer-checks -fno-stack-protector
    -fno-pie>)
target_link_options(reference PRIVATE -no-pie)
target_link_libraries(reference PRIVATE m)
