#!/usr/bin/env python3
"""Plays the game's music with the port's sequencer and the original's machine code, side by side.

usage: tools/port/compare_sound.py <disc image: .bin> [ticks]

Compares after every tick (60 a second) what both write to the sound chip: volumes, pitches, sample
addresses and envelopes of all voices, and the voices that start and stop. Between ticks it fades,
pauses, stops and changes the music like the game, at random. Needs `pip install unicorn`, gcc and
disc/CERBERUS.EXE (make extract).
"""
import ctypes
import pathlib
import random
import re
import struct
import subprocess
import sys
import tempfile

from unicorn import UC_ARCH_MIPS, UC_MODE_LITTLE_ENDIAN, UC_MODE_MIPS32, Uc
from unicorn import mips_const as mips

ROOT = pathlib.Path(__file__).resolve().parents[2]
PACKAGE = b"CERBERUS.PKG;1"
RAM_SIZE = 0x200000
CHIP = 0x1F801C00
STACK = 0x801FFF00
RETURN = 0x80000100  # an address without code, to stop at
MUSIC = 0x80130000   # the bank and the sequence, over game data that the library doesn't use
SEQUENCE_AT = 0x4000
VOICES = 24
FIELDS = ("left", "right", "pitch", "address", "adsr1", "adsr2")
FIELD_OFFSETS = (0, 2, 4, 6, 8, 10)
# Functions that wait for hardware or call the console's firmware
EMPTY = ("EnterCriticalSection", "ExitCriticalSection", "OpenEvent", "EnableEvent", "WaitEvent",
         "ResetCallback", "VSyncCallback", "InterruptCallback", "DMACallback", "printf", "_spu_Fw1ts",
         "SpuClearReverbWorkArea")


def read_package(image):
    with open(image, "rb") as disc:
        def read(sector, size):
            data = bytearray()
            for i in range((size + 2047) // 2048):
                disc.seek((sector + i) * 2352 + 24)
                data += disc.read(2048)
            return bytes(data[:size])

        root = read(16, 2048)[156:]
        folder = read(*struct.unpack_from("<I4xI", root, 2))
        entry = folder.index(PACKAGE) - 33
        return read(*struct.unpack_from("<I4xI", folder, entry + 2))


def find_music(package):
    """Pairs of a sound bank and a sequence that belongs to it: the ones that follow it."""
    found = {}
    bank = None
    for match in re.finditer(b"pBAV|pQES\0\0\0\x01", package):
        at = match.start()
        if match[0] == b"pBAV":
            programs = struct.unpack_from("<H", package, at + 18)[0]
            bank = package[at:at + 0x820 + programs * 512 + 512]
        elif bank is not None:
            end = package.find(b"\xff\x2f\x00", at, at + 0x8000)
            music = package[at:end + 3]
            # Three beginnings of old sequences lie in the package, too, cut off.
            if end > 0 and b"pBAV" not in music and not re.search(b"[\xf0-\xfe]", music[15:]):
                found.setdefault(music, (at, bank))
    return [(at, bank, music) for music, (at, bank) in found.items()]


class Original:
    def __init__(self, exe, symbols):
        self.symbols = symbols
        self.cpu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        self.cpu.mem_map(0, RAM_SIZE)
        self.cpu.mem_map(0x1F800000, 0x10000)
        self.write(struct.unpack_from("<I", exe, 0x18)[0], exe[0x800:])
        for name in EMPTY:
            self.write(symbols[name], struct.pack("<2I", 0x03E00008, 0x24020001))  # return 1

    def write(self, address, data):
        self.cpu.mem_write(address & 0x1FFFFFFF, data)

    def call(self, name, *args):
        names = (mips.UC_MIPS_REG_A0, mips.UC_MIPS_REG_A1, mips.UC_MIPS_REG_A2, mips.UC_MIPS_REG_A3)
        for register, value in zip(names, args):
            self.cpu.reg_write(register, value & 0xFFFFFFFF)
        self.cpu.reg_write(mips.UC_MIPS_REG_SP, STACK)
        self.cpu.reg_write(mips.UC_MIPS_REG_GP, 0x800DDCA8)
        self.cpu.reg_write(mips.UC_MIPS_REG_RA, RETURN)
        self.cpu.emu_start(self.symbols[name], RETURN)
        if self.cpu.reg_read(mips.UC_MIPS_REG_PC) & 0xFFFFFFFF != RETURN:
            sys.exit(f"The original's {name} went astray")
        return ctypes.c_int16(self.cpu.reg_read(mips.UC_MIPS_REG_V0)).value

    def tick(self, levels):
        for i, level in enumerate(levels):
            self.write(CHIP + i * 16 + 12, struct.pack("<H", level))
        self.write(CHIP + 0x188, bytes(8))
        self.call("SsSeqCalledTbyT")
        chip = self.cpu.mem_read(CHIP & 0x1FFFFFFF, 0x200)
        voices = [[struct.unpack_from("<H", chip, i * 16 + at)[0] for at in FIELD_OFFSETS]
                  for i in range(VOICES)]
        on, off = struct.unpack_from("<2I", chip, 0x188)
        return voices, [on, off, struct.unpack_from("<I", chip, 0x198)[0]]


class Port:
    def __init__(self, folder, exe):
        library = f"{folder}/sound.so"
        subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-w", "-std=gnu11", "-fwrapv", "-DPORT",
                        f"-I{ROOT}/include", f"-I{ROOT}/port", "-include", "stdlib.h", "-o", library,
                        f"{ROOT}/tools/port/compare_sound.c", "-lm"], check=True)
        self.library = ctypes.CDLL(library)
        base = struct.unpack_from("<I", exe, 0x18)[0] - 0x800
        for name, size in (("D_800CAA2C", 0x44 * 10), ("D_800CA9FC", 40)):
            at = int(name[2:], 16) - base
            (ctypes.c_char * size).in_dll(self.library, name).raw = exe[at:at + size]

    def call(self, name, *args):
        function = getattr(self.library, name)
        function.restype = ctypes.c_int16
        return function(*args)

    def tick(self):
        voices = ((ctypes.c_uint32 * 6) * VOICES)()
        keys = (ctypes.c_uint32 * 3)()
        self.library.Test_Tick(voices, keys)
        return [list(voice) for voice in voices], list(keys)


def play(exe, symbols, port, bank, music, ticks, seed):
    """Returns the number of notes, or stops at the first difference."""
    chance = random.Random(seed)
    original = Original(exe, symbols)
    data = bank.ljust(SEQUENCE_AT, b"\0") + music
    original.write(MUSIC, data)
    memory = ctypes.create_string_buffer(data, len(data))
    here = ctypes.addressof(memory)
    samples = (ctypes.c_int16 * 4096)()
    notes = 0

    def both(name, *args, pointer=None):
        """Calls it in both. `pointer` is the place in the data for the first argument."""
        theirs = original.call(name, *([MUSIC + pointer] if pointer is not None else []), *args)
        ours = port.call(name, *([ctypes.c_void_p(here + pointer)] if pointer is not None else []),
                         *(ctypes.c_int(arg) for arg in args))
        if name in ("SsVabFakeHead", "SsVabFakeBody", "SsSeqOpen") and ours != theirs:
            sys.exit(f"{name} returns {ours}, the original {theirs}")
        return theirs

    original.call("SpuInit")
    port.call("Mixer_Reset")
    # The envelopes need sound. Loud noise in every block will do, with a loop.
    noise = b"".join(bytes([0, 7 if i % 64 == 63 else 4 if i % 64 == 0 else 2]) + chance.randbytes(14)
                     for i in range(0x7E00))
    port.call("SpuSetTransferStartAddr", 0x1010)
    port.call("SpuWrite", noise, len(noise) - 0x1010)
    both("SsInit")
    original.call("SsSetTableSize", MUSIC - 0x4000, 5, 1)
    port.call("SsSetTableSize", None, 5, 1)
    original.call("SsSetTickMode", 1)
    port.call("SsStart")
    both("SsSetReservedVoice", 16)
    vab = both("SsVabFakeBody", both("SsVabFakeHead", -1, 0x4AB0, pointer=0))
    sequences = [both("SsSeqOpen", vab, pointer=SEQUENCE_AT) for _ in range(2)]
    current = sequences[0]
    both("SsSeqSetVol", current, 0, 0)
    both("SsSeqPlay", current, 1, 0)
    volume = 0
    for tick in range(ticks):
        if volume < 100:
            volume += 1
            both("SsSeqSetVol", current, volume, volume)
        if seed and chance.random() < 0.01:
            action = chance.randrange(6)
            if action == 0:
                both("SsSeqPause", current)
            elif action == 1:
                both("SsSeqReplay", current)
            elif action == 2:  # SwitchMusicSequence
                both("SsSeqStop", current)
                current = sequences[current == sequences[0]]
                both("SsSeqSetVol", current, volume, volume)
                both("SsSeqPlay", current, 1, 0)
            elif action == 3:
                both(chance.choice(("SsSetMono", "SsSetStereo")))
            elif action == 4:
                volume = chance.randrange(100)
            else:
                both("SsSeqClose", current)
                both("SsSeqOpen", vab, pointer=SEQUENCE_AT)
                both("SsSeqPlay", current, 1, chance.randrange(3))
        levels = [port.library.Mixer_GetEnvelope(i) for i in range(VOICES)]
        theirs, their_keys = original.tick(levels)
        ours, our_keys = port.tick()
        if our_keys != their_keys:
            sys.exit(f"tick {tick}: on, off, reverb are {list(map(hex, our_keys))}, "
                     f"in the original {list(map(hex, their_keys))}")
        for i in range(VOICES):
            # A voice that never played has the original's first settings.
            if i < 16 and ours[i] != theirs[i] and ours[i][3]:
                names = [name for name, a, b in zip(FIELDS, ours[i], theirs[i]) if a != b]
                sys.exit(f"tick {tick}, voice {i}: {names} differ: {ours[i]}, "
                         f"in the original {theirs[i]}")
        notes += bin(our_keys[0]).count("1")
        port.library.Test_Mix(samples)
    return notes


def main():
    ticks = int(sys.argv[2]) if len(sys.argv) > 2 else 3000
    exe = (ROOT / "disc/CERBERUS.EXE").read_bytes()
    text = (ROOT / "config/cerberus/symbols.sdk.txt").read_text() + (
        ROOT / "config/cerberus/symbols.game.txt").read_text()
    symbols = {name: int(at, 16) for name, at in re.findall(r"^(\w+) = (0x\w+);", text, re.M)}
    with tempfile.TemporaryDirectory() as folder:
        port = Port(folder, exe)
        for number, (at, bank, music) in enumerate(find_music(read_package(sys.argv[1]))):
            for seed in (0, number + 1):
                notes = play(exe, symbols, port, bank, music, ticks, seed)
                print(f"music at 0x{at:X}{', with changes' if seed else ''}: "
                      f"{notes} notes in {ticks} ticks are the same", flush=True)


if __name__ == "__main__":
    main()
