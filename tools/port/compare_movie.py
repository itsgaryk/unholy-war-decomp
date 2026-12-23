#!/usr/bin/env python3
"""Unpacks all pictures of the game's movies with the port's decoder and the original's machine code.

usage: tools/port/compare_movie.py <disc image: .bin> [step]

Both must give the same codes for the console's movie decoder. With a step of 10, only every tenth picture
is compared. What the decoder's chip then made of the codes can't be compared like this. Needs
`pip install unicorn`, gcc and disc/CERBERUS.EXE (make extract).
"""
import ctypes
import re
import struct
import subprocess
import sys
import tempfile

from compare_sound import ROOT, Original

FRAME = 0x80130000  # over game data that the library doesn't use
CODES = 0x80160000
PART = 2048 - 32
MOST_CODES = 0x20000


def read_frames(image):
    """Yields the name of each movie and its pictures: number, width, height, data."""
    with open(image, "rb") as disc:
        def read(sector):
            disc.seek(sector * 2352 + 24)
            return disc.read(2048)

        root = read(struct.unpack_from("<I", read(16), 156 + 2)[0])
        for match in re.finditer(rb"\w+\.STR;1", root):
            sector, size = struct.unpack_from("<I4xI", root, match.start() - 33 + 2)
            parts = {}
            for i in range(size // 2048):
                data = read(sector + i)
                mark, kind, part, count, number, _, width, height = struct.unpack_from("<4H2I2H", data)
                if (mark, kind) != (0x160, 0x8001):
                    continue
                parts.setdefault(number, []).append(data[32:])
                if part == count - 1:
                    yield match[0].decode(), number, width, height, b"".join(parts.pop(number))


def main():
    step = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    exe = (ROOT / "disc/CERBERUS.EXE").read_bytes()
    text = (ROOT / "config/cerberus/symbols.sdk.txt").read_text()
    symbols = {name: int(at, 16) for name, at in re.findall(r"^(\w+) = (0x\w+);", text, re.M)}
    original = Original(exe, symbols)
    ours = (ctypes.c_uint16 * MOST_CODES)()
    counts = {}
    with tempfile.TemporaryDirectory() as folder:
        library = f"{folder}/movie.so"
        subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-Wall", "-std=gnu11", "-fwrapv", "-DPORT",
                        f"-I{ROOT}/include", f"-I{ROOT}/port", "-o", library,
                        f"{ROOT}/port/movie_decoder.c", f"{ROOT}/tools/port/compare_movie.c"], check=True)
        port = ctypes.CDLL(library)
        for name, number, width, height, data in read_frames(sys.argv[1]):
            if number % step:
                continue
            original.write(FRAME, data)
            original.call("DecDCTvlc", FRAME, CODES)
            blocks = width * height // 256 * 6
            count = port.Movie_UnpackFrame(data, len(data), blocks, ours, MOST_CODES)
            theirs = original.cpu.mem_read((CODES + 4) & 0x1FFFFFFF, count * 2)
            if count == 0 or bytes(ours)[:count * 2] != theirs:
                sys.exit(f"{name}, picture {number}: the codes differ")
            # The rest up to a whole number of the decoder's units must be ends of blocks.
            words = struct.unpack("<H", original.cpu.mem_read(CODES & 0x1FFFFFFF, 2))[0]
            rest = original.cpu.mem_read((CODES + 4 + count * 2) & 0x1FFFFFFF, words * 4 - count * 2)
            if rest != b"\x00\xfe" * (len(rest) // 2):
                sys.exit(f"{name}, picture {number}: the original has more codes")
            counts[name] = counts.get(name, 0) + 1
    for name, count in counts.items():
        print(f"{name}: the codes of {count} pictures are the same")


if __name__ == "__main__":
    main()
