#!/bin/sh
# Builds build/reference/reference on Linux. See tools/reference/README.md.
set -eu
cd "$(dirname "$0")/../.."
command -v cmake >/dev/null && echo 'int main(void) { return 0; }' | gcc -m32 -x c -o /dev/null - 2>/dev/null ||
    tools/port/build.sh linux # installs the compilers
cmake -S tools/reference -B build/reference -DCMAKE_BUILD_TYPE= -DCMAKE_C_FLAGS=-m32 -DCMAKE_ASM_FLAGS=-m32 >/dev/null
cmake --build build/reference -j "$(nproc)" --target reference -- --no-print-directory -s
echo "built build/reference/reference"
