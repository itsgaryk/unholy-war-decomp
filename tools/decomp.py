#!/usr/bin/env python3
"""Inner-loop tools for matching functions. Run `make` once first.

  decomp.py match [unit|function ...]   compile and compare with the original (default: all C)
  decomp.py diff <function>             original and compiled code side by side
  decomp.py asm <function>              the original assembly
  decomp.py draft <function>            a first C draft from m2c
  decomp.py list [unit]                 functions that are not C yet, smallest first
  decomp.py xref <name|address>         functions that use a function or variable
  decomp.py rules [unit ...]            check the source rules
  decomp.py layout                      check that every unkXX member is at offset 0xXX
"""
import glob
import os
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
TARGETS = {
    "boot": ("disc/SLUS_006.76", 0x80010000 - 0x800, 0x80016000),
    "cerberus": ("disc/CERBERUS.EXE", 0x80018800 - 0x800, 0x800DDCA8),
}
MARK = re.compile(r"^\s*INCLUDE_ASM\(\"[^\"]+\",\s*(\S+?)\)", re.M)


def run(*args):
    p = subprocess.run(args, capture_output=True, text=True)
    if p.returncode:
        sys.exit(p.stdout + p.stderr)
    return p.stdout


class Target:
    def __init__(self, name):
        self.name = name
        path, self.delta, self.gp = TARGETS[name]
        self.data = open(path, "rb").read()
        self.symbols = {}
        self.functions = {}  # name -> (address, size, unit)
        for path in glob.glob(f"config/{name}/symbols.*.txt"):
            for m in re.finditer(r"^(\w+)\s*=\s*0x(\w+)", open(path).read(), re.M):
                self.symbols[m[1]] = int(m[2], 16)
        # splat writes every function of a C unit to its own file, whether it is C yet or not.
        # Renaming or moving a function leaves its old file in build/, so the newest file wins.
        by_address = {}
        for path in sorted(glob.glob(f"build/{name}/asm/*matchings/*/*.s"), key=os.path.getmtime):
            text = open(path).read()
            m = re.search(r"^glabel (\S+)\n\s*/\* \w+ (\w{8}) ", text, re.M)
            if m:
                code = re.findall(r"^\s*/\* \w+ 8\w{7} \w{8} \*/", text[m.start():], re.M)
                by_address[int(m[2], 16)] = (m[1], len(code) * 4, path)
        self.paths = {}
        for address, (f, size, path) in sorted(by_address.items()):
            self.functions[f] = (address, size, path.split("/")[-2])
            self.symbols[f] = address
            self.paths[f] = path
        if not self.functions:
            sys.exit("Run `make` first.")

    def word(self, address):
        return struct.unpack_from("<I", self.data, address - self.delta)[0]

    def source(self, unit):
        return f"src/{self.name}/{unit}.c"

    def in_c(self, unit):
        """Functions of a unit that are finished C, and those with a non-matching draft."""
        text = open(self.source(unit)).read()
        stubs = set(MARK.findall(text))
        drafts = set()
        for block in re.findall(r"#ifndef NON_MATCHING\n(.*?)#else", text, re.S):
            drafts |= set(MARK.findall(block))
        names = [f for f, v in self.functions.items() if v[2] == unit]
        return [f for f in names if f not in stubs], [f for f in names if f in drafts]


def compile_unit(target, unit):
    out = f"build/{target.name}/match/{unit}.o"
    p = subprocess.run(
        ["tools/cc.sh", target.name, target.source(unit), out, "-DNON_MATCHING"],
        capture_output=True, text=True,
    )
    if p.returncode:
        return None, p.stdout + p.stderr
    return out, None


def object_code(target, obj):
    """name -> list of (word, resolved?) with every relocation filled in."""
    names, relocs, words, order = {}, {}, {}, []
    text = run("mipsel-linux-gnu-objdump", "-drz", "-j", ".text", obj)
    current = None
    for line in text.splitlines():
        m = re.match(r"([0-9a-f]+) <(.+)>:$", line)
        if m:
            if not m[2].endswith(".NON_MATCHING") and not m[2].startswith((".L", "L8")):
                current = m[2]
                order.append((int(m[1], 16), current))
            continue
        m = re.match(r"\s*([0-9a-f]+):\t([0-9a-f]{8})", line)
        if m:
            words[int(m[1], 16)] = int(m[2], 16)
            continue
        m = re.match(r"\s*([0-9a-f]+): (R_MIPS_\w+)\t(\S+)", line)
        if m:
            relocs[int(m[1], 16)] = (m[2], m[3])
    order.sort()

    def owner(offset):
        best = None
        for start, name in order:
            if start <= offset:
                best = (start, name)
        return best

    def value(symbol):
        m = re.match(r"(.+?)(?:([+-])0x([0-9a-f]+))?$", symbol)
        extra = int(m[3], 16) * (-1 if m[2] == "-" else 1) if m[3] else 0
        if m[1] in target.symbols:
            return target.symbols[m[1]] + extra
        a = re.search(r"_(8[0-9A-Fa-f]{7})$", m[1])
        return int(a[1], 16) + extra if a else None

    result = {}
    ends = [o for o, _ in order[1:]] + [max(words, default=-4) + 4]
    for (start, name), end in zip(order, ends):
        code = []
        for off in range(start, end, 4):
            w, known = words[off], True
            if off in relocs:
                kind, sym = relocs[off]
                if kind == "R_MIPS_26" and sym.startswith(".text"):
                    base = owner((w & 0x3FFFFFF) << 2)
                    fn = target.functions.get(base[1])
                    s = None if fn is None else fn[0] - base[0]
                else:
                    s = value(sym)
                if s is None:
                    known = False
                elif kind == "R_MIPS_26":
                    w = (w & 0xFC000000) | ((w & 0x3FFFFFF) + (s >> 2)) & 0x3FFFFFF
                elif kind == "R_MIPS_LO16":
                    w = (w & 0xFFFF0000) | ((w + s) & 0xFFFF)
                elif kind == "R_MIPS_GPREL16":
                    w = (w & 0xFFFF0000) | ((w + s - target.gp) & 0xFFFF)
                elif kind == "R_MIPS_HI16":
                    low = next(
                        (words[o] & 0xFFFF for o in sorted(relocs)
                         if o > off and relocs[o] == ("R_MIPS_LO16", sym)), 0)
                    low -= (low & 0x8000) << 1
                    full = s + ((w & 0xFFFF) << 16) + low
                    w = (w & 0xFFFF0000) | (((full + 0x8000) >> 16) & 0xFFFF)
            code.append((w, known))
        result[name] = code
    return result


def compare(target, name, code):
    address, size, _ = target.functions[name]
    orig = [target.word(address + i) for i in range(0, size, 4)]
    bad = abs(len(orig) - len(code))
    for o, (w, known) in zip(orig, code):
        if o != w and (known or o >> 16 != w >> 16):
            bad += 1
    return bad, len(orig)


def load():
    return [Target(t) for t in TARGETS]


def find(name):
    for t in load():
        for f, (a, _, _) in t.functions.items():
            if f == name or name.lower() in (f"{a:08x}", f"0x{a:08x}"):
                return t, f
    sys.exit(f"No function called {name}.")


def cmd_match(args):
    jobs = []
    for t in load():
        units = sorted({v[2] for v in t.functions.values()})
        for u in units:
            done, drafts = t.in_c(u)
            if args and u not in args and not set(args) & set(done + drafts):
                continue
            if done or drafts:
                jobs.append((t, u, done, drafts))
    if not jobs:
        sys.exit("Nothing to compare: no C function with that name.")
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        objs = list(pool.map(lambda j: compile_unit(j[0], j[1]), jobs))
    good = total = 0
    failed = False
    for (t, u, done, drafts), (obj, error) in zip(jobs, objs):
        if error:
            print(f"{u}: does not compile\n{error}")
            failed = True
            continue
        code = object_code(t, obj)
        for f in done + drafts:
            if args and u not in args and f not in args:
                continue
            if f not in code:
                print(f"{f}: missing from the compiled unit")
                continue
            bad, n = compare(t, f, code[f])
            total += 1
            good += not bad
            if bad or args:
                kind = "draft, " if f in drafts else ""
                print(f"{f} ({u}): {kind}{'exact' if not bad else f'{bad} of {n} words differ'}")
            failed |= bool(bad) and f not in drafts
    print(f"{good} of {total} functions exact")
    sys.exit(failed)


def disassemble(words, address):
    import rabbitizer

    out = []
    for i, w in enumerate(words):
        out.append(rabbitizer.Instruction(w, address + 4 * i).disassemble())
    return out


def cmd_diff(args):
    import difflib

    t, name = find(args[0])
    address, size, unit = t.functions[name]
    obj, error = compile_unit(t, unit)
    if error:
        sys.exit(error)
    code = object_code(t, obj).get(name)
    if code is None:
        sys.exit(f"{name} is not C yet.")
    left = disassemble([t.word(address + i) for i in range(0, size, 4)], address)
    right = disassemble([w for w, _ in code], address)
    for tag, a, b, c, d in difflib.SequenceMatcher(None, left, right, False).get_opcodes():
        for i in range(max(b - a, d - c)):
            l = left[a + i] if a + i < b else ""
            r = right[c + i] if c + i < d else ""
            at = f"{address + 4 * (a + i):08X}" if a + i < b else " " * 8
            print(f"{at} {' ' if tag == 'equal' else '|'} {l:<42} {r}")
    bad, n = compare(t, name, code)
    print("exact" if not bad else f"{bad} of {n} words differ")


def cmd_asm(args):
    t, name = find(args[0])
    print(open(t.paths[name]).read())


def cmd_draft(args):
    t, name = find(args[0])
    unit = t.functions[name][2]
    context = f"build/{t.name}/match/{unit}.ctx.c"
    os.makedirs(os.path.dirname(context), exist_ok=True)
    p = subprocess.run(
        [".tools/gcc-2.7.2/cpp", "-undef", "-lang-c", "-P", "-DM2CTX", "-Iinclude",
         f"-Iinclude/{t.name}", t.source(unit), context], capture_output=True, text=True)
    if p.returncode:
        sys.exit(p.stderr)
    print(run(sys.executable, ".tools/m2c/m2c.py", "-t", "mipsel-gcc-c", "--context", context,
              t.paths[name]))


def cmd_list(args):
    rows = []
    for t in load():
        for f, (a, size, unit) in t.functions.items():
            if (not args or unit in args or t.name in args) and f not in t.in_c(unit)[0]:
                rows.append((size, f, unit))
    for size, f, unit in sorted(rows):
        print(f"{size:6} {f:<24} {unit}")


def cmd_xref(args):
    name = args[0]
    if re.fullmatch(r"(0x)?8[0-9a-fA-F]{7}", name):
        name = r"\w+_" + name[-8:].upper()
    pattern = re.compile(rf"\b{name}\b")
    for path in sorted(glob.glob("build/*/asm/*matchings/*/*.s")):
        hits = [l.strip() for l in open(path) if pattern.search(l) and "/*" in l]
        if hits and os.path.basename(path) != f"{name}.s":
            print(f"{os.path.basename(path)[:-2]}: {len(hits)}  {hits[0].split('*/')[-1].strip()}")


RULES = [
    (r"\bvolatile\b(?!.*HW)", "volatile is for hardware registers only (say HW in a comment)"),
    (r"\(\s*(?:s8|u8|char)\s*\*\s*\)\s*[^;]*\+\s*0x", "raw offset added to a byte pointer: use a struct member"),
    (r"\bdo\s*\{\s*\}\s*while\s*\(\s*0\s*\)", "empty do/while used to steer the compiler"),
    (r"\bif\s*\(\s*[01]\s*\)", "constant condition used to steer the compiler"),
    (r"\bregister\b.*\basm\b", "variable pinned to a register"),
    (r"\bM2C_\w+", "left over from the m2c draft"),
    (r"\b__asm__\b|\basm\s*\(", "inline assembly outside a macro header"),
]


def cmd_rules(args):
    bad = 0
    for path in sorted(glob.glob("src/*/*.c")):
        if args and os.path.basename(path)[:-2] not in args:
            continue
        text = open(path).read()
        # Drafts are not held to the rules: they are not counted as matched.
        text = re.sub(r"#ifndef NON_MATCHING.*?#endif[^\n]*",
                      lambda m: "\n" * m[0].count("\n"), text, flags=re.S)
        for i, line in enumerate(text.splitlines(), 1):
            if "RULE-EXCEPTION" in line:
                continue
            for pattern, why in RULES:
                if re.search(pattern, line):
                    print(f"{path}:{i}: {why}")
                    bad += 1
    print("rules: " + (f"{bad} findings" if bad else "clean"))
    sys.exit(bool(bad))


def cmd_layout(args):
    """Members named unkXX must be at offset 0xXX of their struct."""
    checks = []
    for path in sorted(glob.glob("include/*.h") + glob.glob("include/cerberus/*.h")):
        text = re.sub(r"/\*.*?\*/", "", open(path).read(), flags=re.S)
        structs = re.findall(r"^typedef struct \{\n(.*?)^\} (\w+);", text, re.S | re.M)
        structs += [(b, f"struct {n}") for n, b in
                    re.findall(r"^struct (\w+) \{\n(.*?)^\};", text, re.S | re.M)]
        header = os.path.relpath(path, "include")
        for body, name in structs:
            body = re.sub(r"\{[^{}]*\}", "", body)
            for member in re.findall(r"\b(unk[0-9A-F]+)\b(?=\s*[;\[])", body):
                checks.append((header, name, member, int(member[3:], 16)))
    os.makedirs("build/cerberus/match", exist_ok=True)

    def offsets(header):
        """Compile one header alone: unit headers may declare the same function differently."""
        source = f"build/cerberus/match/layout_{os.path.basename(header)[:-2]}.c"
        with open(source, "w") as out:
            print(f'#include "common.h"\n#include "{header}"\nint g_layout[] = {{', file=out)
            for owner, name, member, _ in checks:
                if owner == header:
                    print(f"    (int)&(({name} *)0)->{member},", file=out)
            print("};", file=out)
        p = subprocess.run(["tools/cc.sh", "cerberus", source, source[:-1] + "o"],
                           capture_output=True, text=True)
        if p.returncode:
            sys.exit(p.stdout + p.stderr)
        words = re.findall(r"^\s*\.word\s+(\d+)$", open(source[:-1] + "o.s").read(), re.M)
        return [int(w) for w in words]

    headers = list(dict.fromkeys(c[0] for c in checks))
    with ThreadPoolExecutor() as pool:
        found = [offset for part in pool.map(offsets, headers) for offset in part]
    if len(found) != len(checks):
        sys.exit(f"layout: read {len(found)} offsets for {len(checks)} members")
    bad = 0
    for (header, name, member, want), got in zip(checks, found):
        if want != got:
            print(f"{header}: {name}.{member} is at 0x{got:X}")
            bad += 1
    print("layout: " + (f"{bad} wrong" if bad else f"{len(checks)} members right"))
    sys.exit(bool(bad))


if __name__ == "__main__":
    commands = {k[4:]: v for k, v in globals().items() if k.startswith("cmd_")}
    if len(sys.argv) < 2 or sys.argv[1] not in commands:
        sys.exit(__doc__)
    commands[sys.argv[1]](sys.argv[2:])
