#!/usr/bin/env python3
"""Writes the tables that connect the original's code with the port's functions (README.md).

Usage: tables.py <the port's Linux program, with symbols> <output.c>
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CODE = range(0x8001D054, 0x800C59A0)
RENAMED = {"main": "GameMain", "setjmp": "Game_SetJmp", "longjmp": "Game_LongJmp"}
ASSEMBLY = ("Game_SetJmp", "Game_LongJmp")


def tool(*arguments):
    return subprocess.run(arguments, capture_output=True, text=True, check=True).stdout


def read_functions(program):
    """Name: (source file, kind of result, number of arguments), from the debugging information."""
    types, functions = {}, {}
    unit = entry = function = None
    text = tool("readelf", "--debug-dump=info", "--wide", program)
    for line in text.splitlines():
        m = re.match(r"\s*<(\w+)><(\w+)>: Abbrev Number: \d+(?: \((\w+)\))?", line)
        if m:
            depth, offset, tag = int(m[1], 16), int(m[2], 16), m[3]
            entry = {"tag": tag, "depth": depth, "arguments": 0}
            types[offset] = entry
            if tag == "DW_TAG_compile_unit":
                unit = entry
            elif tag == "DW_TAG_subprogram":
                function = entry
                entry["unit"] = unit
            elif tag == "DW_TAG_formal_parameter" and function and depth == function["depth"] + 1:
                function["arguments"] += 1
            continue
        m = re.match(r"\s*<\w+>\s+DW_AT_(name|type|abstract_origin|byte_size|encoding|low_pc|declaration)\s*:\s*(.*)", line)
        if m and entry is not None:
            value = re.sub(r"^\(\w+\) ", "", m[2].strip())  # newer versions name the form first
            if m[1] == "name":
                value = value.rsplit("): ", 1)[-1]
            elif m[1] in ("type", "abstract_origin"):
                value = int(re.match(r"<(\w+)>", value)[1], 16)
            else:
                value = int(value.split()[0], 0)
            entry[m[1]] = value

    def result(entry):
        """0: none, else its size in bytes, below 0 if it has a sign"""
        while entry.get("tag") in ("DW_TAG_typedef", "DW_TAG_const_type", "DW_TAG_volatile_type"):
            if "type" not in entry:
                return 0
            entry = types[entry["type"]]
        size = entry.get("byte_size", 4)
        return -size if entry.get("encoding") in (5, 6) else size

    for entry in types.values():
        if entry["tag"] == "DW_TAG_subprogram" and "low_pc" in entry:
            # Of a function that was also inlined, the copy refers to the description.
            origin = types[entry["abstract_origin"]] if "abstract_origin" in entry else entry
            kind = result(types[origin["type"]]) if "type" in origin else 0
            if "name" in origin:
                functions[origin["name"]] = (origin["unit"]["name"], kind, origin["arguments"])
    # The rest: those that the compiler found to be the same as another one
    for entry in types.values():
        if entry["tag"] == "DW_TAG_subprogram" and "name" in entry and "declaration" not in entry:
            kind = result(types[entry["type"]]) if "type" in entry else 0
            functions.setdefault(entry["name"], (entry["unit"]["name"], kind, entry["arguments"]))
    return functions


def main():
    program, output = sys.argv[1:]
    names = {}
    for file in ("symbols.sdk.txt", "symbols.game.txt"):
        for line in (ROOT / "config/cerberus" / file).read_text().splitlines():
            m = re.match(r"(\w+) = (0x[0-9A-Fa-f]+);", line)
            if m:
                names[m[1]] = int(m[2], 16)
    functions = read_functions(program)
    symbols = {line.split()[0].split("@")[0]: line.split()[1]
               for line in tool("nm", "-P", program).splitlines()}
    for name in list(functions) + list(symbols):
        m = re.fullmatch(r"\w*func_([0-9A-F]{8})|(?:D|GsSetProjection)_([0-9A-F]{8})\w*", name)
        if m:
            names.setdefault(name, int(m[1] or m[2], 16))

    own = {name for name, kind in symbols.items() if kind == "T" and name not in ASSEMBLY}

    code, data = {}, {}
    for name, address in names.items():
        if address not in CODE:
            data.setdefault(address, name)
            continue
        native = RENAMED.get(name, name)
        if symbols.get(native) not in ("T", "U", "W", "i"):
            code.setdefault(address, (name, None, 0, 0, 0))
            continue
        if native not in functions and native in own:
            sys.exit(f"tables.py: no debugging information for {native}")
        unit, kind, arguments = functions.get(native, ("port/", 4, 4))  # one of the C library
        # gte.c is left out: the interpreter runs the original's own code of that library.
        library = "port/" in unit and not unit.endswith("/gte.c")
        code[address] = (name, native, library, kind, arguments)

    with open(output, "w") as out:
        out.write('/* Generated by tools/reference/tables.py. */\n#include "reference.h"\n\n')
        for name, native, *_ in code.values():
            if native:
                out.write(f'extern char native_{name}[] __asm__("{native}");\n')
        out.write("\nconst Function g_functions[] = {\n")
        for address, (name, native, library, kind, arguments) in sorted(code.items()):
            pointer = f"native_{name}" if native else "0"
            out.write(f'    {{0x{address:08X}, "{name}", {pointer}, {int(library)}, {kind}, {arguments}}},\n')
        out.write("};\nconst u32 g_functionCount = sizeof(g_functions) / sizeof(g_functions[0]);\n")
        out.write("\nconst Variable g_variables[] = {\n")
        for address, name in sorted(data.items()):
            out.write(f'    {{0x{address:08X}, "{name}"}},\n')
        out.write("};\nconst u32 g_variableCount = sizeof(g_variables) / sizeof(g_variables[0]);\n")


if __name__ == "__main__":
    main()
