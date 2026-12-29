# Matching a function

The goal is C that the original compiler turns into the original bytes, and that a programmer on the
original team could have written. Matching is closed ([UNMATCHED.md](UNMATCHED.md)), so
this page is only for work on the functions that are left. The rules for source are in [AGENTS.md](../AGENTS.md#rules), and also
apply here: a function that breaks one is a draft, whatever its bytes.

## Commands

These come on top of those in [AGENTS.md](../AGENTS.md#commands):

| Command | What it does |
|---|---|
| `P tools/decomp.py list [unit]` | Functions that are not C yet, smallest first |
| `P tools/decomp.py draft <function>` | A first draft from m2c |
| `P tools/decomp.py match [unit\|function]` | Compile and compare. The inner loop. |
| `P tools/decomp.py diff <function>` | Original and compiled code side by side |
| `P tools/decomp.py asm <function>` | The original assembly |

`P` is `.tools/venv/bin/python`. Both executables have a `main`: `diff main` shows the boot program's, `diff
8009A1CC` the game's.

## The compiler

GCC 2.7.2 with two changed numbers (below) and `-O2 -G8 -mcpu=8000`, then Sony's assembler ASPSX 2.21
(emulated by maspsx). This is settled, so do not change flags to fix a mismatch:

- `-mcpu=8000` lets a product stay in `$lo` (`mflo` away from its `mult`, or into `$t0` or `$t7`) and
  keeps `a && b` as two branches instead of `sltiu`/`and`. No other `-mcpu` does both.
- The original's compiler counts 4 cycles for a load, not 3. No GCC 2.7 build we found does, so
  `make setup` patches that number into `cc1` (`tools/patch_cc1.py`). It moves loads one place
  earlier: before `$sp` is adjusted, or between the `lui` and `ori` of a constant. A build of GCC from
  source with 5 cycles, or 3, matches fewer functions.
- It also counts 12 cycles for a whole-number multiply, not 17, and the same script patches that.
  PickStartPoint is exact only at 12, and no function that is exact at 17 is lost.
- Drafts from before 2026-12-23 were tuned against `-mcpu=4000` and 3 cycles: compare them again
  before working on them.
- GCC 2.7.2 was told apart from 2.6.3 on 445 raw drafts: 13 functions match only with 2.7.2, none
  only with 2.6.3. GCC 2.8 and later fail on simple functions.
- ASPSX 2.21 shows in `ori` for small constants and in `lui/addiu/addu $at` for indexed globals.
- Sony's libraries are PSY-Q 4.2 and were built with other tools. They stay assembly.

## Patterns

### Units, data and drafts

- A unit is one source file, `src/cerberus/u_<address>.c`, with its header in
  `include/cerberus/`. Unit boundaries come from which functions share `$gp` variables: only the
  file that defines a small variable reaches it through `$gp`. Boundaries between two such groups
  are a guess. Moving one is fine: edit `config/cerberus/splat.yaml` and `config/units.csv`. Rename a
  unit when its purpose is clear.
- Read-only data also shows the boundaries. A file's strings come before its jump tables, and a table
  starts at a multiple of 8 bytes from the start of the file's data. When strings and tables come out in
  the wrong order, the unit is several source files.
- Functions stay in address order. `INCLUDE_ASM` stands in for one that is not C yet: replace it
  with the C.
- Keep a function that does not match yet as a draft. It is not built or counted:

  ```c
  #ifndef NON_MATCHING
  INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003A648);
  #else
  /* What is left: ... */
  void func_8003A648(void) { ... }
  #endif
  ```
- **Variables reached through `$gp`** are defined at the top of the unit that owns them (`s32
  g_zzz;`, no `extern`, no value). All others are only declared `extern` in the owning unit's
  header. The data itself still comes from the generated assembly.
- A small struct or array whose later members also go through `$gp` was `static` in the original: the old
  assembler reaches `symbol+offset` that way only for a static. Write it as one at file level, under its
  `D_` address name (a static inside a function gets a made-up name that the generated data can't place).
  Two units must never use the same static name: the linker would merge them without an error.
  Write `FILE_STATIC` instead of `static` there, for the port.
- The port ([docs/PORT.md](PORT.md)) compiles these files too, with `PORT` defined. Use
  `#ifdef PORT` in `src/` only when a macro in a header can't do it, and say why. A loop that waits for
  the ticks has `WAIT_TICK()` in it.
- An element of a small array is not reached through `$gp`. If the original does that, the element is a
  variable of its own (`g_lastSfxVoice`).

### Headers and tools

- `include/sdk.h` holds the Sony library declarations that are used.
- Shared types: `include/object.h` (objects, weapons, attacks, warriors, sides), `include/scratch.h`
  (scratchpad), `include/gte.h` (coprocessor macros), `include/fixed.h` (`Vec3`, `FixedMul`). Run
  `tools/decomp.py layout` after changing a struct: it checks that every `unkXX` member is at 0xXX.
- `include/world.h` has the ground, sectors, lights and the world; `include/strategy.h` has the map, the
  teams and the pieces of the strategy mode. `VEC_ADD` in `include/fixed.h` and `GET_CELL_FACES` in
  `include/strategy.h` are `do { } while (0)` macros because the original's were: the compiler moves no
  instruction across the edge of a loop, so a load or store that will not stay in place often means a macro.
- `match` compares code only. A wrong string shows in `make`: read strings from the disc file.
- Check how many arguments a call really has: m2c takes leftovers in `$a1` to `$a3` for arguments.
  Two false ones cost ThinkDasher its registers and suggested a shared variable that wasn't there.
- Large functions of one kind are often copies of each other. `include/cerberus/computer.h` has the
  parts of those that steer the computer's warriors; solve one, then the others match almost at once.
- Compare the branch targets first: a store that belongs inside the `if` looks like a scheduling
  difference.

### Types

- After a call, a missing `sll 24` means that the prototype in that file returned `s32`; an extra one means `s8`.
- `lbu`, `sll 24`, `bltz` is a test of the top bit of a `u8`: `flags << 24 < 0`.
- Plain `char` was unsigned in the original build and is signed in ours, so write `u8`.
- `addu $v0, $sN, $zero` right before a branch on `$v0` means the flag in `$sN` is an `s8`.
- A load that looks dead may be the value that the function returns.
- `if (!(flag = f() == 7) || ...)` with an `s8` flag keeps a register of its own for the test.
- `extern T name[]`, used as `name[0]`, is loaded again after each store and mixes direct and register
  addresses. A bit test with `sllv` and `and`, not `srav` and `andi 1`, has an unsigned mask.

### Macros

- When the first arm of an `if`/`else` sits far from its test, behind a later jump, the test was in a
  `do { } while (0)` macro: the loop pass moves such an arm out of line.
- A macro whose block starts with a pointer (`Vec3 *from_ = (from);`) reads `x` through a register and `y` and
  `z` straight from the address.
- The long run of `mult`s through `$t0` to `$t5` is `VEC_DOT(a, b)`. With the `0x6882` range tests before it and
  `SquareRoot12` after it, it is `VEC_LENGTH(v)`, a macro with `? :` (an inline function does not match).
- When the loads for a call come after the stores before it, those stores were in a `do { } while (0)`
  macro (`SET_CELL_OWNER`).
- A macro can be a plain `{ }` block instead of `do { } while (0)`, whose loop raises the priority of
  the registers inside it. Try both.
- `mult`, `mflo`, `mfhi`, `srl`, `sll`, `or` is `FixedMul(a, b, shift)`; a 64-bit C multiply doesn't match.
- An arm that ends a macro such as FADE_IN can lie far from its test. The compiler moves it behind
  the nearest jump at the loop level of the place it goes to, so where it lies tells which
  `do { } while (0)` macros are inside one another (DrawPanelBar).

### Inline functions

- Many functions contain an earlier function of the same file. Mark that one `__inline__` and call it.
- Inline functions that answer yes or no return `s8`; that keeps the extra register copy before the branch.
- When such a function (one that answers yes or no) has several ways out, or its answer is compared again, put the answer in a local
  `s8 result` and return it once at the end.
- The locals of an inline function get an area of their own on the stack, aligned to 8 bytes: a gap in
  the frame often means a missing inline function.
- A run of direct accesses (`lui`, then `lb sym`) between ones through a register: that part was an
  inline function, even one as small as `*count += change`.
- The local of an inline function lands 8 bytes off when its place on the stack was still taken.
  Each call that is given the address of a local (`f(&other)`) keeps that local alive one block
  further out, so count the blocks around it: `if (same) { ... } return 0;` against `if (!same)
  return 0;` (SpawnPower).
- A global used in an inline function is reached directly each time; the same lines written out in
  the caller keep its address in a register. Two forms of one block in a function show which is which.

### Branches and loops

- A choice between two values that comes out as `sltu` and `negu`, where the original branches, was a
  `switch`, or two calls in `if`/`else`.
- `MapPos *pos = &array[i]` inside a loop, with `other[i]` left indexed, sets the loop up in the
  original's order.
- A loop counter only disappears (its test becomes a compare of addresses) if no other loop uses that
  variable. Addresses set up after the test at the start of a loop: `if (n) { a = ...; do { } while }`.
- `tip = a; if (...) tip = b;` fills the delay slot of the branch; `else` doesn't.
- `x >= low && x <= high` becomes one comparison of `x - low`; two `slti` mean nested ifs.
- `break` with a store inside a `do { } while` loop keeps byte loads from moving out of the loop.
- `if (a) f(1); else f(2);` is not `f(a ? 1 : 2)`: the first loads the argument straight into its
  register, twice (UpdateBriefingScreen).
- `goto` into the other arm of an `if` is real when a branch jumps backwards into a long block
  (UpdateSwallower).
- One pointer that is counted up (`unit++`) puts the address of the last member used in the
  register; `units[i]` puts the address of the element there. A loop that counts down to 0 and is
  followed by one without `i = 0` was written `for (i = N; i != 0; i--)` (BeginTurn).
- A last call that two branches share can be written once after them. It makes the function shorter
  for the register allocator than two copies that are merged later (DrawPanelBar).
- `s32 bit = 1 << i;` and then `mask & bit` keeps the shift by itself. `mask & (1 << i)` becomes
  `(mask >> i) & 1` (DrawMapHud).

### Addresses, loads and stores

- Reach a global that is part of a struct as a struct member (`g_messageBox.kind`, not `D_800E09B1`). The
  compiler orders loads and stores differently around a separate variable.
- `lui` for `SCRATCHPAD` kept in a saved register, against one at each use: `SCRATCHPAD->` and
  `g_scratch.` were mixed in one function.
  A read-modify-write of a scratchpad member often needs `SCRATCHPAD->`.
- A load of a plain global moves past a store through a struct pointer, but not past a store through a
  `u32 *`.
- `(array + i)->member` puts the address in a register, `array[i].member` uses the symbol each time.
  It also decides the order of the operands of an `addu`. `extern T name[]` without a size keeps the
  address in a register across a read-modify-write (`name[0]++`), a sized global doesn't.
- Take the address of an attack before its member (`WEAPON_ATTACK(weapon)->damage`):
  `weapon->attacks[level].damage` swaps the operands of the `addu`.
- An address kept in a register over a call (`lui`, `addiu`, then `0x0($sN)`) for what looks like a
  small global means it is a member of a larger struct: `g_cameras[0].view.heading`, not `D_8012476A`.
- A store to a local whose address is taken stays before a load through a pointer to a plain value,
  but not before a load of a struct member: the original read the member through its own pointer.
- An address made from the register of another global (`addiu $a0, $s0, 0x6F`) proves that both are
  members of one struct: the compiler never relates two symbols (`TurnState` in UpdateTurn).

### Locals

- The original sometimes uses one local for two values in turn. A sign extension or a register that has
  no other reason is the evidence. Say what both values are in a comment.
- When all else in a very large function matches but the saved registers are shifted, one local was
  used for several values. Try every subset of the candidates by script: 128 variants take seconds.
