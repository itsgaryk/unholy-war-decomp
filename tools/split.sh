#!/bin/sh
# Splits an executable from disc/ into assembly and data under build/<target>/.
# Usage: tools/split.sh <target>
set -eu
cd "$(dirname "$0")/.."
t=$1
mkdir -p "build/$t"
.tools/venv/bin/python -m splat split "config/$t/splat.yaml" > "build/$t/split.log" 2>&1 || {
    tail -20 "build/$t/split.log" >&2
    exit 1
}
{
    printf 'OBJS_%s := ' "$t"
    grep -oE "build/$t/obj/[^ (]+\.o" "build/$t/$t.ld" | sort -u | tr '\n' ' '
    echo
} > "build/$t/files.mk"
touch "build/$t/.split"
