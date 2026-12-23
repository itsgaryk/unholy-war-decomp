# Functions that do not match

Matching was closed on 23 December 2026 at 778 of 796 game functions (96.76% of the code by size).
The 18 below have a written C draft that does not compile to the original bytes. The build does not
use these drafts: it takes the original assembly, generated from your own copy of the game, so both
executables are still byte-exact. They are not counted as matched.

"Words" are 4-byte instructions that differ, as `tools/decomp.py match <function>` reports them.
Each draft is in `src/cerberus/`, under `#ifndef NON_MATCHING`. Where it says more about what is left
and what was tried, that note is above the draft.

Two of them, marked *, can be made exact, but only with a trick the rules in
[AGENTS.md](../AGENTS.md) forbid.

A port cannot use the assembly, so each draft has to be checked for the same behaviour as the
original before it is used there.

## System and menus

| Function (address) | Unit | What it does | How far off | What is left, and what was tried |
|---|---|---|---|---|
| `ShadeViewport` (0x80098D98) | `draw_2d` | Adds a darkened rectangle over the text window | 2 of 46 words | One register: a product lands in `$t0`, not `$v0`. The same macro is exact elsewhere. `xref` finds no caller. Well over 100 variants. |
| `BuildSheets` (0x80040028) | `image_sheets` | Finds a sheet's pictures in the image bank | 12 of 109 | A count is added without the original's branch, and three registers are rotated. Well over 100 variants. |
| `MoveMapCursor` (0x8008B5E4) | `menu_control` | Moves the cursor in a two-row menu | 4 of 138 | `next` is in `$v1`, not `$a0`. About 150 variants and 18,000 random changes. |

## Strategy mode

| Function (address) | Unit | What it does | How far off | What is left, and what was tried |
|---|---|---|---|---|
| `ShowMatchResults` (0x80079F08) | `map_powers` | Results screen | 29 of 889 | Two width variables have each other's register. Several hundred variants by script. |
| `FindPlans` (0x800AA370) | `computer_player` | Lists and scores the computer's moves | One extra instruction (45 of 355 words, mostly shifted) | An address stays in a register before the last loop. The original probably had a second use that the compiler removed. Only a cast through a number gets to 1 word. |

## 3D drawing

| Function (address) | Unit | What it does | How far off | What is left, and what was tried |
|---|---|---|---|---|
| `PrepareObjectDraw` (0x8001F108) | `object_draw` | Gets an object ready to be drawn | 2 of 465 | One branch goes to a test instead of past it. About 70 forms. |
| `IsOverFace` (0x80035F58) | `u_80034748` | Tests if a position is above a face | 2 of 212 * | Exact only by adding a number to a byte pointer. |
| `SetMovingTextureUVs` (0x8008E61C) | `model_draw` | Lays out moving or vertex-mapped textures | 22 of 326 | Only the stack frame: the original keeps 16 more bytes. About 150 forms. |
| `FindExitEdge` (0x80035C98) | `u_80034748` | Finds the edge where a path leaves a face | 173 of 176 | Registers only. A plain wrapper for the inline function it seems to have had changes nothing. |

## Combat

| Function (address) | Unit | What it does | How far off | What is left, and what was tried |
|---|---|---|---|---|
| `ReadyFighter` (0x800587BC) | `u_8005242C` | Makes a fighter ready | 4 of 391 | One register, for the yes/no value of `FaceEnemy`. |
| `func_80031B8C` (0x80031B8C) | `u_8002F7F4` | Moves the view on by one frame, easing in and out | 4 of 259 | One value is in `$v1`, not `$s0`. |
| `LoadCharacterFiles` (0x80057A3C) | `u_8005242C` | Loads a character's files, one step at each call | 6 of 266 | Two registers swapped. About 250 forms and random changes. |
| `func_8004045C` (0x8004045C) | `u_80040340` | Finds the image a sheet draws with | 11 of 210 | `$t3` and `$t4` are swapped. The change that would fix it breaks `func_80040348`. |
| `func_80043ABC` (0x80043ABC) | `u_80040340` | Aims weapons at a target | 19 of 495 * | Exact only with a jump into a `do { } while (0)` block. |
| `func_8004E0F0` (0x8004E0F0) | `u_8004D55C` | Tests whether an object can use a part of another | Only a jump table differs | The code is exact, but four cases of the first table go to another case's `return`. About 200 forms. |
| `StepAngle` (0x800524D0) | `u_8005242C` | Turns a heading by a limited step | Not close | Registers and order of tests. It is probably inlined into `TurnObjectTowards`; no signature tried gives either. |
| `TurnObjectTowards` (0x80052548) | `u_8005242C` | The same, for a warrior | Not close | As above. |
| `FaceVelocity` (0x800525D4) | `u_8005242C` | Turns a warrior the way it is moving | 48 of 71 | Registers around the calls. |
