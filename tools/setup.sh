#!/bin/sh
# Installs the toolchain into .tools/. Needs: python3 (with venv), git, curl, make, gcc,
# and a mipsel binutils (Debian/Ubuntu: apt install binutils-mipsel-linux-gnu).
set -eu
cd "$(dirname "$0")/.."

GCC_VERSIONS="2.7.2"
MASPSX=2ef6e9cdd32a08d63955bd1982cb07d2c9e912fc
M2C=c632946b8cfbe8fce442b522dba92dfa72f1f317
PERMUTER=860b6d95b5350c2677c89b0c195c7bf3bb6bad0b

command -v mipsel-linux-gnu-as >/dev/null || {
    echo "mipsel-linux-gnu-as not found: apt install binutils-mipsel-linux-gnu" >&2
    exit 1
}
mkdir -p .tools

for v in $GCC_VERSIONS; do
    [ -x ".tools/gcc-$v/cc1" ] && continue
    mkdir -p ".tools/gcc-$v"
    curl -sSfL "https://github.com/decompals/old-gcc/releases/download/0.7/gcc-$v.tar.gz" |
        tar xz -C ".tools/gcc-$v"
done

# The build uses a copy with the original's load timing: see tools/patch_cc1.py.
mkdir -p .tools/gcc-2.7.2-load4
cp .tools/gcc-2.7.2/cpp .tools/gcc-2.7.2-load4/
python3 tools/patch_cc1.py .tools/gcc-2.7.2/cc1 .tools/gcc-2.7.2-load4/cc1

checkout() {
    [ -d ".tools/$2" ] || git clone -q "https://github.com/$1" ".tools/$2"
    git -C ".tools/$2" checkout -q "$3"
}
checkout mkst/maspsx maspsx "$MASPSX"
checkout matt-kempster/m2c m2c "$M2C"
checkout simonlindholm/decomp-permuter permuter "$PERMUTER"

[ -x .tools/venv/bin/python ] || python3 -m venv .tools/venv
.tools/venv/bin/pip install -q -U pip setuptools wheel
.tools/venv/bin/pip install -q -r tools/requirements.txt
echo "Toolchain ready."
