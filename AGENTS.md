# The Unholy War: agent guide

A byte-exact decompilation of the PlayStation game, and a native Windows build made from the same source.
**Matching and naming are closed.** Most work now is on the Windows build. Keep this file under 6 KB: details go in `docs/`.

## Where to read on

Read only what your task needs.

| For | Read |
|---|---|
| the Windows build: how it works, its files, testing | [docs/PORT.md](docs/PORT.md) |
| finding where the port differs from the original | [tools/reference/README.md](tools/reference/README.md) |
| dividing, merging and publishing work | [docs/WORKFLOW.md](docs/WORKFLOW.md) |
| matching a function: compiler, patterns, drafts | [docs/MATCHING.md](docs/MATCHING.md) |
| the 18 functions that do not match | [docs/UNMATCHED.md](docs/UNMATCHED.md) |
| what has no name yet, traps of the rename tool | [docs/NAMES.md](docs/NAMES.md) |

## Never

- Commit anything from the game: executables, data, disassembly, or anything in `disc/` or `build/`. This repository is public.
- Merge a change to `src/` or `include/` before `make progress` has printed both `byte-exact` lines. GitHub's checks have no
  disc, so they can't see that it broke.
- Publish a release or a tag. That is the owner's decision.

## Commands

For the original build, run `make setup`, `make extract DISC=...` and `make` once first (see the README). The port needs none of that.

| Command | What it does |
|---|---|
| `make` | The gate: rebuilds both executables and compares them with the originals |
| `make progress` | The gate, then updates `progress/functions.csv` and the README |
| `P tools/decomp.py rules [unit]` | Checks the source rules |
| `P tools/decomp.py xref <name\|address>` | Functions that use a function or variable |
| `P tools/decomp.py layout` | Checks the struct members' offsets. Run it after changing a struct, and `tools/port/struct_sizes.py` too |
| `P tools/rename.py <list>` | Renames symbols, struct members and units everywhere |
| `tools/port/build.sh` | Builds the port for Windows and Linux, in `build/port/` |
| `build/port/linux/unholy-war --self-test` | Tests that need no disc |

`P` is `.tools/venv/bin/python`.

## Source that both builds share

- The port compiles the files in `src/cerberus/` too, with `PORT` and `NON_MATCHING` defined. Use `#ifdef PORT` in `src/` only when
  a macro in a header can't do it, and say why. What is new for the port lives in `port/`.
- A loop that waits for the ticks has `WAIT_TICK()` in it. Write `FILE_STATIC` for `static` at file level.
- Shared types are in `include/`: `object.h`, `scratch.h`, `gte.h`, `fixed.h`, `world.h`, `strategy.h`; Sony's libraries in `sdk.h`.
  Shared headers and `tools/` have a single owner: change them in a small pull request of their own.
- Keep the original's behaviour, its bugs included, unless it crashes on Windows.

## Rules

`decomp.py rules` checks what it can. A function that breaks one is a draft, whatever its bytes.

- One definition per type and one declaration per global, in a header.
- Typed struct members, never an offset added to a byte pointer.
- No tricks to steer the compiler: stray `volatile`, empty blocks, empty `do { } while (0)`, dummy
  variables, `+ 0`, pinned registers. A trick that works is a hint about the real source.
  One exception: a local variable that nothing uses may stay when the function matches no other way
  after a real attempt. It always has a comment that says that the match needs it and that its
  purpose is unknown. Such a function counts as matched.
- No inline assembly, unless the original was: GTE macros go in a shared header.
  A function that was wholly assembly is listed in `config/original_asm.csv` (`address,reason`).
- Keep the original's bugs and label them `/* BUG: ... */`.
- Each local variable has one meaning and a name that says it.

Check these by hand, as `decomp.py rules` does not catch them:

- A block copied into several functions is one `static inline` helper, if it still matches as one.
- A flag mask uses the header's names (`~(CARD_BUSY | CARD_SAVE)`), not a number (`~0x18`).
- A `do { } while (0)`, self-assignment or reused variable that the match needs has a comment.
- A bug in the original has a `/* BUG: ... */` label.

## Names and layout

Name a thing for what the code does with it: a string, a library call or what it plainly computes is
evidence. Where you can't tell, keep the address name (`IsInView`, `D_800DE93C`, `unk1C` for a
struct member at offset 0x1C): no name is better than a wrong one. A name that is likely but not
certain gets `/* Name guessed. */` at its definition or declaration.

| Kind | Style |
|---|---|
| Function | `VerbNoun` |
| Global | `g_lowerCamel` |
| Struct type | `UpperCamel`; Sony's types keep their names |
| Member, local, parameter | `lowerCamel` |
| Constant, enum value | `UPPER_SNAKE` |
| Source file (unit) | `lower_snake`, for what all of it is about |

Rename with `tools/rename.py` and then run `make progress`. Read [docs/NAMES.md](docs/NAMES.md) first.

Four spaces, braces of functions on their own line and others at the end of the line, C89, at most
100 columns, `/* */` comments. No original source survives, so this style is our choice.
