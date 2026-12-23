#!/usr/bin/env python3
"""Renames symbols, struct members and units everywhere at once, from a list.

  rename.py <list file>        (or - for standard input)

One rename on each line, `#` starts a comment:

  func_80099C40  ReadFile      a function or global: every whole word in src/, include/, config/,
  D_800DE93C     g_frameCount    docs/ and tools/. An address name is also written to the target's
  g_oldName      g_newName       symbols.game.txt, which keeps the address findable.
  Side.unk38     cursorColor   a struct member (Struct is the typedef or tag that declares it)
  u_80099C40     file_read     a unit: its source, header, splat.yaml and units.csv

Member uses are found by compiling every unit and following the compiler's errors, so the tree must
compile before. Run `make progress` afterwards: it is the check that nothing changed.
"""
import glob
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
TEXT = ("src/**/*.[ch]", "include/**/*.h", "config/**/*", "docs/*.md", "tools/*", "*.md")


def files():
    skip = {"tools/rename.py", "tools/requirements.txt"}
    found = {p for pattern in TEXT for p in glob.glob(pattern, recursive=True)}
    return sorted(p for p in found if os.path.isfile(p) and p not in skip)


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def write(path, text):
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write(text)


def replace_all(names):
    """Whole words, all names in one pass."""
    if not names:
        return
    pattern = re.compile(r"\b(%s)\b" % "|".join(map(re.escape, names)))
    for path in files():
        old = read(path)
        new = pattern.sub(lambda m: names[m[1]], old)
        if new != old:
            write(path, new)


def target_of(address):
    return "boot" if 0x80010000 <= address < 0x8001D000 else "cerberus"


def record(new, address):
    """Adds `new = address` to symbols.game.txt, in address order."""
    path = f"config/{target_of(address)}/symbols.game.txt"
    lines = read(path).rstrip("\n").split("\n")
    value = lambda s: (m := re.match(r"\w+\s*=\s*0x(\w+)", s)) and int(m[1], 16)
    at = next((i for i, s in enumerate(lines) if value(s) and value(s) > address), len(lines))
    code = re.search(r"^\w*\s*\b%s\s*\(" % new, "\n".join(map(read, glob.glob("src/**/*.c",
                     recursive=True))), re.M)
    lines.insert(at, f"{new} = 0x{address:08X};" + (" // type:func" if code else ""))
    write(path, "\n".join(lines) + "\n")


def symbols(renames):
    words = set()
    for path in files():
        words.update(re.findall(r"\w+", read(path)))
    for old, new in renames.items():
        if new in words:
            sys.exit(f"{new} is already used")
        if old not in words:
            sys.exit(f"{old} is not found")
    if len(set(renames.values())) != len(renames):
        sys.exit("two names become the same")
    replace_all(renames)
    for old, new in renames.items():
        m = re.fullmatch(r"(?:func|D)_(8[0-9A-F]{7})", old)
        if m and not any(re.search(r"^%s\s*=" % new, read(p), re.M)
                         for p in glob.glob("config/*/symbols.*.txt")):
            record(new, int(m[1], 16))


def units(renames):
    for old, new in renames.items():
        paths = glob.glob(f"src/*/{old}.c") + glob.glob(f"include/*/{old}.h")
        if not paths or glob.glob(f"src/*/{new}.c") or glob.glob(f"include/*/{new}.h"):
            sys.exit(f"cannot rename unit {old} to {new}")
        for p in paths:
            subprocess.run(["git", "mv", p, f"{os.path.dirname(p)}/{new}{p[-2:]}"], check=True)
    names = dict(renames)
    names.update({o.upper() + "_H": n.upper() + "_H" for o, n in renames.items()})
    replace_all(names)


def definition(struct):
    """(path, start, end) of the text that declares a struct or union."""
    for path in sorted(glob.glob("include/**/*.h", recursive=True) + glob.glob("src/**/*.c",
                                                                              recursive=True)):
        text = read(path)
        for m in re.finditer(r"\b(?:struct|union)\b\s*(\w*)\s*\{", text):
            depth, i = 1, m.end()
            while depth:
                depth += {"{": 1, "}": -1}.get(text[i], 0)
                i += 1
            tail = re.match(r"\s*(\w*)", text[i:])
            if struct in (m[1], tail[1]):
                return path, m.end(), i
    sys.exit(f"no struct {struct}")


def compile_unit(path):
    target = path.split("/")[1]
    out = f"build/{target}/rename/{os.path.basename(path)}.o"
    p = subprocess.run(["tools/cc.sh", target, path, out, "-DNON_MATCHING"],
                       capture_output=True, text=True)
    return p.stderr + p.stdout if p.returncode else ""


def compile_all():
    """The compiler's messages for every unit, drafts included."""
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        return "".join(pool.map(compile_unit, sorted(glob.glob("src/*/*.c"))))


def members(renames):
    """renames: [(struct, old, new)]"""
    while renames:
        batch, rest = {}, []
        for struct, old, new in renames:
            if old in batch:
                rest.append((struct, old, new))
                continue
            path, start, end = definition(struct)
            text = read(path)
            body, n = re.subn(r"\b%s\b(?=\s*(\[[^;]*)?\s*[;,:])" % old, new, text[start:end])
            if n != 1:
                sys.exit(f"{struct}.{old} is declared {n} times")
            write(path, text[:start] + body + text[end:])
            batch[old] = new
            replace_all_text(f"{struct}.{old}", f"{struct}.{new}")
        follow(batch)
        renames = rest


def replace_all_text(old, new):
    for path in files():
        text = read(path)
        changed = re.sub(r"\b%s\b" % re.escape(old), new, text)
        if changed != text:
            write(path, changed)


def fix(path, number, old, new):
    """Renames the use at or after a line. A use of another struct's member of the same name, which
    the compiler then rejects under the new name, is left alone."""
    text = read(path)
    start = sum(len(s) + 1 for s in text.split("\n")[:number - 1])
    end = start + sum(len(s) + 1 for s in text[start:].split("\n")[:8])
    for m in re.finditer(r"(\.|->)(\s*)%s\b" % old, text[start:end]):
        at = start + m.end() - len(old)
        write(path, text[:at] + new + text[at + len(old):])
        output = compile_unit(path) if path.endswith(".c") else compile_all()
        if f"has no member named `{new}'" not in output:
            return True
    write(path, text)
    return False


def fix_macros(old, new):
    """Renames the uses inside #define bodies, unless the compiler then rejects one."""
    saved = {}
    for path in glob.glob("src/*/*.c") + glob.glob("include/**/*.h", recursive=True):
        text = read(path)
        changed = re.sub(r"^[ \t]*#define(?:.*\\\n)*.*", lambda m: re.sub(
            r"(\.|->)(\s*)%s\b" % old, r"\g<1>\g<2>" + new, m[0]), text, flags=re.M)
        if changed != text:
            saved[path] = text
            write(path, changed)
    if saved and f"has no member named `{new}'" not in compile_all():
        return True
    for path, text in saved.items():
        write(path, text)
    return False


def follow(batch):
    while True:
        output = compile_all()
        errors = set(re.findall(r"^(\S+?):(\d+): .*has no member named `(\w+)'", output, re.M))
        other = [s for s in output.split("\n") if re.match(r"\S+:\d+: (?!warning)", s)]
        if not errors:
            if other:
                sys.exit("\n".join(other[:10]))
            return
        done = [fix(p, int(n), old, batch[old]) for p, n, old in sorted(errors) if old in batch]
        if not any(done):
            done = [fix_macros(old, batch[old]) for old in {m for _, _, m in errors} if old in batch]
        if not any(done):
            sys.exit("fix by hand (probably in a macro):\n" + "\n".join(
                f"{p}:{n}: {m}" for p, n, m in sorted(errors)[:20]))


def main():
    if len(sys.argv) != 2 or sys.argv[1] in ("-h", "--help"):
        sys.exit(__doc__)
    text = sys.stdin.read() if sys.argv[1] == "-" else read(sys.argv[1])
    syms, mems, moves = {}, [], {}
    for line in text.split("\n"):
        words = line.split("#")[0].split()
        if not words:
            continue
        if len(words) != 2:
            sys.exit(f"not a rename: {line}")
        old, new = words
        if "." in old:
            mems.append((*old.split("."), new))
        elif glob.glob(f"src/*/{old}.c"):
            moves[old] = new
        else:
            syms[old] = new
    if mems:
        members(mems)
    if syms:
        symbols(syms)
    if moves:
        units(moves)
    print(f"renamed {len(syms)} symbols, {len(mems)} members, {len(moves)} units")


if __name__ == "__main__":
    main()
