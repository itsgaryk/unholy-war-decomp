#!/bin/sh
# Compiles one C file the way the original was built: GCC, then Sony's old assembler (emulated by
# maspsx). The intermediate files stay next to the object, for debugging.
# Usage: tools/cc.sh <target> <in.c> <out.o> [extra cpp flags]
set -eu
target=$1
in=$2
out=$3
shift 3
cd "$(dirname "$0")/.."

GCC=${GCC:-2.7.2-game}
ASPSX=2.21

mkdir -p "$(dirname "$out")"
".tools/gcc-$GCC/cpp" -undef -lang-c -Iinclude "-Iinclude/$target" -D__GNUC__=2 -Dpsx -D__psx__ \
    -Dmips -D_LANGUAGE_C "$@" "$in" "$out.i"
".tools/gcc-$GCC/cc1" -quiet -mcpu=8000 -mgas -fgnu-linker -msoft-float -O2 -G8 -w \
    -o "$out.s" "$out.i"
.tools/venv/bin/python .tools/maspsx/maspsx.py --aspsx-version=$ASPSX --expand-div \
    --use-comm-section --use-comm-for-lcomm --macro-inc -G8 < "$out.s" > "$out.a"
# Sony's assembler loads the two halves of an unaligned word at a fixed address through the target
# register itself, not through $at. maspsx leaves such a load to GNU as, which uses $at.
sed -E 's/^[[:space:]]*lw([lr])\t(\$[0-9a-z]+),([A-Za-z_][A-Za-z0-9_+]*)$/\tlui\t\2,%hi(\3)\n\tlw\1\t\2,%lo(\3)(\2)/' \
    "$out.a" > "$out.m"
mipsel-linux-gnu-as -EL -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 \
    -I. "-Ibuild/$target/include" -o "$out" "$out.m"
