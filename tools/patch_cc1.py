#!/usr/bin/env python3
"""Makes the compiler that built the game out of a stock GCC 2.7.2.

The original compiler waited 4 cycles for a load where the stock one waits 3, and 12 for a whole-number
multiply where the stock one waits 17. In config/mips/mips.md the first is one number:

    (define_function_unit "memory" 1 0
      (and (eq_attr "type" "load") (eq_attr "cpu" "!r3000,r4600,r4650"))
      3 0)          <- 4 0

The second is in the "imuldiv" unit, in the entry for type "imul" that covers our -mcpu: 17 becomes 12.

The build turns both into constants in the functions below and in one table. Changing those gives the
same output as building GCC with the edited file, without needing a 32-bit compiler.

Usage: tools/patch_cc1.py <stock cc1> <patched cc1>
"""
import hashlib
import os
import sys

STOCK = "f2714650b4d1903eb65d882a16e0e0d566b4dd89c98924be17832f2f145bcbd5"
PATCHED = "a9bee386282d785b7ff3212b7c82b256098041e8a190e31cdd7e7dd7e2a5593e"
MOV_EAX = 0xB8  # mov $constant, %eax: how each of these functions returns a constant

# Range in the file, and the constants to replace. Written by genattrtab from the patterns above.
FUNCTIONS = [
    (0x161C80, 0x163C70, {3: 4, 17: 12}),  # result_ready_cost
    (0x164599, 0x166057, {17: 12}),  # imuldiv_unit_ready_cost
    (0x1660BD, 0x168B1C, {3: 4}),  # memory_unit_ready_cost
    (0x168B1C, 0x16A505, {0x10002: 0x10003, 0x10003: 0x10004}),  # memory_unit_blockage_range
    (0x175F8F, 0x176C0F, {17: 12}),  # imuldiv_unit_blockage
    (0x176C0F, 0x17C9AF, {2: 3, 3: 4}),  # memory_unit_blockage
]
MAX_BLOCKAGE = 0x274FE0  # the "memory" entry of function_units[]


def main(source, dest):
    code = bytearray(open(source, "rb").read())
    if hashlib.sha256(code).hexdigest() != STOCK:
        sys.exit(f"{source} is not the expected GCC 2.7.2 build.")
    for start, end, changes in FUNCTIONS:
        for i in range(start, end - 4):
            value = int.from_bytes(code[i + 1 : i + 5], "little")
            if code[i] == MOV_EAX and value in changes:
                code[i + 1 : i + 5] = changes[value].to_bytes(4, "little")
    code[MAX_BLOCKAGE] = 4
    if hashlib.sha256(code).hexdigest() != PATCHED:
        sys.exit("The patched compiler is not the expected one.")
    with open(dest, "wb") as out:
        out.write(code)
    os.chmod(dest, 0o755)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
