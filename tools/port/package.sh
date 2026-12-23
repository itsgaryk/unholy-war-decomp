#!/bin/sh
# Puts the Windows build together as players get it: build/port/release/unholy-war-windows/ and the
# .zip file of it. No game data goes in. It does not publish anything.
set -eu
cd "$(dirname "$0")/../.."

tools/port/build.sh windows

build=build/port/windows
out=build/port/release
folder=$out/unholy-war-windows
sdl_licence=$build/_deps/sdl-src/LICENSE.txt
mingw_licence=/usr/share/doc/mingw-w64-common/copyright
for file in "$sdl_licence" "$mingw_licence"; do
    [ -f "$file" ] || { echo "No licence text: $file" >&2 && exit 1; }
done

rm -rf "$out"
mkdir -p "$folder"
cp "$build/unholy-war.exe" "$build/SDL3.dll" "$folder"
i686-w64-mingw32-strip "$folder/unholy-war.exe"
# With the line ends that Notepad of any age shows.
sed 's/$/\r/' port/release/README.txt >"$folder/README.txt"
{
    echo "Licences of the parts of this program that others wrote."
    echo
    echo "=== SDL 3 (SDL3.dll) ==="
    echo
    cat "$sdl_licence"
    echo
    echo "=== MinGW-w64 runtime (in unholy-war.exe) ==="
    echo
    cat "$mingw_licence"
    echo
    echo "=== GCC runtime library (in unholy-war.exe) ==="
    echo
    echo "libgcc is under the GNU GPL 3 with the GCC Runtime Library Exception 3.1, which allows"
    echo "a program compiled with GCC to be passed on under terms of its own."
    echo "https://www.gnu.org/licenses/gcc-exception-3.1.html"
} | sed 's/\r*$/\r/' >"$folder/LICENSES.txt"

(cd "$out" && python3 -m zipfile -c unholy-war-windows.zip unholy-war-windows)
echo "made $out/unholy-war-windows.zip"
