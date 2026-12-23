#!/bin/sh
# Builds the port on Linux: build/port/windows/unholy-war.exe and build/port/linux/unholy-war.
# Usage: tools/port/build.sh [windows|linux]     without a name: both
# The first time it installs the compilers, if it may (Debian or Ubuntu, as root or with sudo).
set -eu
cd "$(dirname "$0")/../.."

missing=
command -v cmake >/dev/null || missing="$missing cmake"
command -v make >/dev/null || missing="$missing make"
command -v i686-w64-mingw32-gcc >/dev/null || missing="$missing gcc-mingw-w64-i686"
echo 'int main(void) { return 0; }' | gcc -m32 -x c -o /dev/null - 2>/dev/null ||
    missing="$missing gcc-multilib"
if [ -n "$missing" ]; then
    echo "Installing:$missing"
    sudo=
    [ "$(id -u)" = 0 ] || sudo=sudo
    $sudo apt-get update -qq
    $sudo apt-get install -y -qq $missing >/dev/null
fi

for system in ${1:-windows linux}; do
    folder=build/port/$system
    case $system in
    windows) set -- "-DCMAKE_TOOLCHAIN_FILE=$PWD/port/windows.cmake" ;;
    linux) set -- -DCMAKE_C_FLAGS=-m32 -DCMAKE_ASM_FLAGS=-m32 ;;
    *) echo "Unknown system: $system" >&2 && exit 2 ;;
    esac
    cmake -S port -B "$folder" -DCMAKE_BUILD_TYPE= "$@" >/dev/null
    cmake --build "$folder" -j "$(nproc)" -- --no-print-directory -s
    echo "built $folder"
done
