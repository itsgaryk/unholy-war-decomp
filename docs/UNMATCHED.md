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

The port cannot use the assembly, so it uses the drafts. All 18 behave like the original: see
[Behaviour](#behaviour) below.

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
| `ReadyFighter` (0x800587BC) | `fighters` | Makes a fighter ready | 4 of 391 | One register, for the yes/no value of `FaceEnemy`. |
| `StepCameraMove` (0x80031B8C) | `camera` | Moves the view on by one frame, easing in and out | 4 of 259 | One value is in `$v1`, not `$s0`. |
| `LoadCharacterFiles` (0x80057A3C) | `fighters` | Loads a character's files, one step at each call | 6 of 266 | Two registers swapped. About 250 forms and random changes. |
| `GetSheetImage` (0x8004045C) | `weapons` | Finds the image a sheet draws with | 11 of 210 | `$t3` and `$t4` are swapped. The change that would fix it breaks `MakeImageSprite`. |
| `AimWeapons` (0x80043ABC) | `weapons` | Aims weapons at a target | 19 of 495 * | Exact only with a jump into a `do { } while (0)` block. |
| `CanUsePart` (0x8004E0F0) | `object_update` | Tests whether an object can use a part of another | Only a jump table differs | The code is exact, but four cases of the first table go to another case's `return`. About 200 forms. |
| `StepAngle` (0x800524D0) | `fighters` | Turns a heading by a limited step | Not close | Registers and order of tests. It is probably inlined into `TurnObjectTowards`; no signature tried gives either. |
| `TurnObjectTowards` (0x80052548) | `fighters` | The same, for a warrior | Not close | As above. The draft uses the inline function `TurnTowards`. |
| `FaceVelocity` (0x800525D4) | `fighters` | Turns a warrior the way it is moving | 48 of 71 | Registers around the calls. |

## Behaviour

Checked on 23 December 2026 with [tools/reference](../tools/reference/README.md), which runs the original's
machine code and the port's version of a function from the same memory, and compares the result, all memory
outside the stack and the coprocessor. This compares the drafts as the port compiles them, not as the original
compiler does.

- **In play:** demo fights, runs with random buttons, and four strategy matches against the computer of
  160,000 ticks (21 minutes) each. No difference.
- **With altered inputs:** about 750,000 calls with altered arguments and memory, for the branches that play
  did not reach. About half of them count: in the others the original itself fails.

One draft was wrong and is corrected: `TurnObjectTowards` turned by only half of what the
original turns by. The game never calls that function.

| Function | Instructions of the original that ran | Those that did not |
|---|---|---|
| `ShowMatchResults` | 880 of 888 | Four checks for a division by zero or overflow; one `if` for scenario 211, read by hand (0x8007AC24) |
| `FindPlans` | 353 of 354 | A score below 0 becomes 0, read by hand (0x800AA6BC) |
| `ReadyFighter` | 382 of 390 | Checks for a division by zero or overflow |
| `AimWeapons` | 471 of 494 | Can't run: a matrix turned over in its own place, and an angle below 0 after `& 0xFFF` |
| The other 14 | All | |

`ShadeViewport` and `TurnObjectTowards` were only checked with altered inputs, since nothing calls them, and
so was `ShowMatchResults`, as no run got to the end of a match.

Differences are left only for inputs that the game can't give: a score above 300 or a side other than 0 and 1
(`ShowMatchResults`), a material that neither moves, shines nor has coordinates at its corners
(`SetMovingTextureUVs`), an empty weapon slot that still has a range (`AimWeapons`), a character number
outside the table (`FindPlans`), and a camera that lies on the table of handlers (`StepCameraMove`).
