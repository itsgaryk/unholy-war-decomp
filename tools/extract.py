#!/usr/bin/env python3
"""Copies the two executables out of your own disc image into disc/ and checks them.

Usage: python3 -I tools/extract.py <image.bin|image.cue|image.iso> <output folder>
"""
import hashlib
import os
import re
import struct
import sys

FILES = {
    "SLUS_006.76": "7281d0ed6a79376822314b88bc4194cde3738c61",
    "CERBERUS.EXE": "9282135bf09471838c7574677d36f057d57e204d",
}


class Disc:
    def __init__(self, path):
        self.f = open(path, "rb")
        raw = self.f.read(12) == b"\x00" + b"\xff" * 10 + b"\x00"
        self.size, self.skip = (2352, 24) if raw else (2048, 0)

    def read(self, lba, length):
        out = bytearray()
        while len(out) < length:
            self.f.seek(lba * self.size + self.skip)
            out += self.f.read(2048)
            lba += 1
        return bytes(out[:length])


def root_files(disc):
    pvd = disc.read(16, 2048)
    if pvd[1:6] != b"CD001":
        sys.exit("This is not a PlayStation disc image.")
    lba, size = struct.unpack_from("<I", pvd, 158)[0], struct.unpack_from("<I", pvd, 166)[0]
    data, pos = disc.read(lba, size), 0
    while pos < len(data):
        length = data[pos]
        if length == 0:
            pos = (pos // 2048 + 1) * 2048
            continue
        name = data[pos + 33 : pos + 33 + data[pos + 32]].decode("ascii", "replace")
        yield (
            name.split(";")[0],
            struct.unpack_from("<I", data, pos + 2)[0],
            struct.unpack_from("<I", data, pos + 10)[0],
        )
        pos += length


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    image, out = sys.argv[1:]
    if image.lower().endswith(".cue"):
        named = re.search(r'FILE\s+"([^"]+)"', open(image).read()).group(1)
        folder = os.path.dirname(image)
        image = os.path.join(folder, named)
        if not os.path.exists(image):
            bins = [f for f in os.listdir(folder or ".") if f.lower().endswith(".bin")]
            if len(bins) != 1:
                sys.exit(f"Cannot find {named}. Give the .bin file instead.")
            image = os.path.join(folder, bins[0])
    disc = Disc(image)
    found = {name: (lba, size) for name, lba, size in root_files(disc)}
    os.makedirs(out, exist_ok=True)
    for name, sha1 in FILES.items():
        if name not in found:
            sys.exit(f"{name} is not on this disc. The US version (SLUS-00676) is needed.")
        data = disc.read(*found[name])
        if hashlib.sha1(data).hexdigest() != sha1:
            sys.exit(f"{name} differs from the US version (SLUS-00676).")
        with open(os.path.join(out, name), "wb") as f:
            f.write(data)
        print(f"{name}: OK")


if __name__ == "__main__":
    main()
