# The Windows build: plan

The goal is a native Windows program compiled from the source in `src/`, which reads its data from the
player's own disc image. Windows is the only target for now. Nothing here should make another system
harder than it has to be, and the section on 64 bits says what one would still need.

Numbers and claims marked **(tested)** come from experiments on 23 December 2026, described at the end.

## Building it

On Linux, with nothing prepared but git (Debian or Ubuntu; it installs the compilers it misses):

```
tools/port/build.sh
```

This makes `build/port/windows/unholy-war.exe`, with `SDL3.dll` next to it, and
`build/port/linux/unholy-war`, the same program without a window for quick tests. No game files are
needed until it is started: `unholy-war <disc image>`. `--help` lists the options. GitHub builds both
for each pull request and runs `--self-test`, which needs no disc, on Linux and two versions of Windows.

### Starting it on Windows

1. Get `unholy-war.exe` and `SDL3.dll` from the build above, or, signed in to GitHub, from the newest
   green run of [checks on main](https://github.com/itsgaryk/unholy-war-decomp/actions/workflows/checks.yml?query=branch%3Amain):
   the artifact `port-windows`, at the bottom of the run's page. GitHub keeps it for 7 days. Unpack
   it into one folder.
2. Start `unholy-war.exe` and choose the `.cue` file of your own disc image (American version,
   SLUS-00676), or drag that file onto it. The `.bin` file has to be next to it. The program
   remembers it in `unholy-war.ini`.
3. The program isn't signed, so Windows may show a blue warning: "More info", then "Run anyway". A
   text window opens beside the game and shows messages.

**Where it stands (steps 1 to 3 done):** the title screen, the menus, the options, the story pages, the
strategy map and Mayhem fights work with the keyboard and draw properly under Wine, with music and
sound effects. The movies play with sound. Enter or Z skips the intro, and each of the two company logos
after five seconds. Games are saved to `memcard1.mcd`, a memory card image next to the program.
300,000 ticks (39 minutes) of demo fights ran without a stop. All of Sony's functions exist, and some do nothing yet. `--verbose` names each
empty function that the game calls.

Things that every part has to know:

- **Interfaces** are in `port/*.h`; the table in [Order of work](#order-of-work) says who owns which file.
  Each empty function is already in the right file, so nobody needs to touch another's. Change a shared
  header (`port.h`, `include/`) in a small pull request of its own.
- **Time** goes on only in `Port_Wait` and `Port_Update` (`port/platform.c`). They call `Gpu_Update`,
  `Disc_Update` and `Mixer_Update`, which do what Sony's interrupts did.
- **Sony's names clash with the system's** (`RECT`, `setjmp`, `printf`): a file includes either `sdk.h` or
  system and SDL headers. `host.h` and `renderer.h` connect the two sides.
- **Addresses** of variables come from the names in `config/cerberus/` and from `D_800DE93C`-like names. A
  variable that `src/` defines and that has neither is not at its original place; there is none now.
- **Sizes** of the structs are checked by the compiler. After a struct changes, run `tools/port/struct_sizes.py`.
- **Movies** take the first 110 seconds of a run. `--no-movies` leaves them out.
- **Comparing runs**: with `--headless --fixed-clock --stop-after N` a run ends with a checksum of all
  memory. The same program gives the same one each time.
  Use `setarch -R`: path finding (`g_pathEdges`) and face cutting (`corners` in the scratchpad) leave addresses
  of stack variables in the memory, as they do in the original.
- **Drawing** can be checked with `--draw-test`, which needs a window but no disc. It compares blending,
  textures, lines and more with the console's rules, pixel by pixel. GitHub's machines have no OpenGL
  3.3, so run it under Wine with `Xvfb` after a change to `port/draw_list.c` or `port/render*`.
- **Sound**: `--write-sound F` writes what is played to a `.wav` file, also with `--headless`.
  `tools/port/compare_sound.py` plays the sequenced music with the port and with the original's machine code
  and compares every note.
- **Mistakes in game code** are found with [tools/reference](../tools/reference/README.md), which runs the original
  next to the port and names the function that differs. Run it after changes to `src/` or `gte.c`.
- **Division by zero** ends the program on Windows. The original has a `break` there, so it never
  divides by zero either: such a crash means that a value before it is wrong.

## Controls

The keyboard is controller 1. Gamepads take controllers 1 and 2 in the order in which they are found,
and the first one works together with the keyboard. A game for two therefore needs two gamepads. To
the game, a gamepad is an analog controller, with its buttons in the console's places.

| Console | Key |
|---|---|
| Directions | Arrow keys |
| Cross, circle, square, triangle | Z, X, A, S |
| L1, R1, L2, R2 | Q, W, 1, 2 |
| Start, select | Enter, Backspace or right Shift |

F11 or Alt+Enter changes between a window and the full screen. Keys are named by their place on a
US keyboard.

## Settings

`unholy-war.ini`, next to the program, is written at the first start with a window: the disc image,
full screen, the window's size, the volume and the keys (`port/settings.c` has them all).
`--headless` runs don't read it. `UNHOLY_WAR_SETTINGS` names another file.

## Release

`tools/port/package.sh` makes `build/port/release/unholy-war-windows.zip`: the program, `SDL3.dll`,
`README.txt` (`port/release/`) and `LICENSES.txt`. No game data goes in. GitHub's checks make the
same folder. Publishing it, with a tag or a GitHub release, is the project owner's decision and has
not been taken.

## The approach in short

1. **The matched source is shared, not copied.** The port compiles the files in `src/cerberus/` with a
   modern compiler. Only the bottom layer is new: Sony's libraries, the coprocessor macros, and one
   unit (`movie`). It lives in `port/`.
2. **A 32-bit program.** The game keeps addresses in `s32` variables in about 1,600 places
   **(tested)** and its files hold 32-bit offsets that it turns into addresses in place. In 32 bits all
   of that works as written. A 32-bit program runs on every current 64-bit Windows.
3. **The game's memory keeps its original addresses.** The program reserves the console's 2 MB at
   0x80000000 and its 1 KB of fast memory at 0x1F800000. Each game variable is linked at its original
   address. The initial values come from `CERBERUS.EXE` on the player's disc when the game starts, so
   neither the repository nor a finished program contains them.
4. **The original is the test.** A small interpreter, used only as a development tool, runs the
   original machine code. As both sides have the same memory layout, a test can run one frame in each
   and compare all of the game's memory.

This is not an emulator: no MIPS code runs in the finished program, and there are no hardware
registers. The memory layout is the game's own data layout. The drawing packets are the game's own
data structures, because the C code writes them.

## What the game uses, and what replaces it

The game code calls 121 library functions.

| Area | Used by the game | Replacement in `port/` |
|---|---|---|
| Coprocessor (GTE) | 58 macros in `include/gte.h`, in 18 units; 395 of the uses are in `model_draw`. Collision, path and shot code use it too. | `gte.c`: exact whole-number functions on a plain struct, with the same rounding, limits and FLAG bits. Not floating point: the results steer the game. |
| Fixed-point assembly | `FixedMul`, `VEC_DOT`, `VEC_DOT_SV`, `SV_DOT` | 64-bit C multiplication, in the header |
| libgte | `SquareRoot12`, `MulRotMatrix(0)`, `ApplyRotMatrixLV`, `VectorNormalSS`, `InitGeom` | `gte.c`, exact as well (table-based, so compare with the original for all inputs that matter) |
| libgpu | Ordering table, `DrawOTag`, `LoadImage`, `MoveImage`, `ClearImage`, draw and display settings, sync callbacks | `draw_list.c` walks the finished table once per frame and turns each packet into triangles; `render_gl.c` draws them |
| libspu | 24 voices, keys, volume, pitch, envelope, reverb setting, sample upload | `mixer.c`: decodes the samples, adds the reverb and mixes at 44.1 kHz |
| libsnd | Sequenced music: open, play, pause, stop, volume, instrument bank | `sequencer.c`: plays the SEQ data through the mixer |
| libcd | File search, `CdRead`, `TRACK*.XA` music with volume | `disc.c`: reads `.cue`/`.bin` or `.iso`; `xa.c`: decodes the music. An `.iso` has no usable XA music or video, so say so to the player. |
| libpress, streaming | `PlayMovie` only | `movie.c` replaces `PlayMovie`: reads the `.STR` file and keeps time by the sound, which `xa.c` plays; `movie_decoder.c` makes the pictures |
| Memory card library | `card_screens`, the 14 `MemCard…` functions | `card.c`: `memcard1.mcd` next to the program, a standard 128 KB card image in the layout that PlayStation emulators read |
| libetc, libapi | Controllers, `VSync`, timer 2, events, critical sections | `platform.c`: window, input and time, through SDL |
| libc, heap | `sprintf`, `strcpy`, `strchr`, `setjmp`, `malloc3` | The C library, except `malloc3`: a copy of the original's allocation order, inside the original heap area, so that addresses stay comparable |
| Boot program | `SLUS_006.76` starts the game, then a demo of another game | Not used. `port/main.c` calls the game's `main` with the same arguments and starts it again when it ends. |

Not needed: `EnterCriticalSection`, `FlushCache`, `_96_remove` and the like become empty functions.

### Libraries and licences

The build downloads SDL 3.4.14 from its GitHub releases and checks its checksum.

| Library | For | Licence |
|---|---|---|
| SDL 3 | Window, input, sound output, files | zlib |
| OpenGL 3.3, loaded through SDL | Drawing | Part of the system |

Everything else is our own code. Two fitting shortcuts are left out: PsyCross, a ready-made
stand-in for Sony's libraries, because its behaviour would be hard to compare exactly and it would set
the structure of the port; and FFmpeg, which is large for two small, well-known formats. Do not copy code
from emulators: many are GPL.

### Drawing

The console has one 1024 x 512 picture memory. The game uploads textures and palettes to places in it, and packets
name those places. The renderer keeps that as one 16-bit texture, and the shader looks up palette
colours. The program draws the frame into a separate, larger target, so 3D edges can be sharper than
the original at any window size. `renderer.h` describes the two parts. The frame's size follows the
window, up to 8 times the original's. The parts to get right were:

- the four semi-transparency modes, and the "mask" bit of each texel that turns them on;
- the texture window, 5-bit colours and dithering;
- textures without perspective correction, which the game hides by splitting near faces;
- `MoveImage` from the picture on screen (pause and menu backgrounds): the game copies only
  from one frame to the other, so this stays within the larger picture;
- triangles wider than 1023 or higher than 511 pixels, which the console leaves out;
- mirrored textures: the console looks at a pixel's corner, the port at points inside it;
- packets link by the lower 24 bits of an address. The upper 8 are always 0x80, because all packets
  are in the memory block.

The picture has the original shape (4:3). Widescreen would change game code and is not part of this plan.

### 60 pictures a second

The game's own clock gives 30 turns a second, and its speed, its rules and the comparison with the original
depend on that. So the turns stay, and `in_between.c` adds a picture halfway between each two. With
`frame_rate = 30` in `unholy-war.ini` it does nothing.

- `gte.c` notes for each corner that it projects the vertex, the matrix and the address in the packet where
  it goes. `MARK_THING` in the game's drawing functions says which node or prop is being drawn, and
  `COPY_POINT` that a corner is copied. The original build defines both as nothing.
- When the game gives a list to `DrawOTag`, the corners are moved to the middle between now and a turn
  earlier, in 3D, and the list is drawn into a second picture first. A thing is found in the last turn by the
  address of its node. The ground and all that is new only follow the camera.
- Faces that have left the screen since the last turn are added, as their edge can still be seen halfway.
- After a jump of the camera, or a turn of more than 0.1 seconds, there is no picture in between.
- `draw_list.c` shows both pictures 16.7 ms apart. The game's own is shown about 8 ms later than without this.
- Text, bars and other flat pictures are not moved: they change 30 times a second. Movies have their own
  rate.
- The setup screens load their background each turn and wait for the blank, as in the original. Some of their turns take
  50 ms, so they reach 52 to 60 pictures a second.
- Nothing is written to the game's memory: with `--fixed-clock`, the checksum at the end is the same for
  30 and 60.

`--show-rate` says each second how many turns and pictures there were.

### Time

Timer 2 interrupts the original about 128 times a second and counts up `ticks`. `RunFrame` waits 4
or 5 ticks, which gives 30 frames a second. The game also waits in empty loops, about 30 of them, for
`ticks`, for a file and for a sample upload.

- No thread or interrupt touches game memory. The port advances `ticks`, music and callbacks only at fixed
  points: `VSync`, the "is it done" functions of the libraries, a `WAIT_TICK()` macro in the two
  loops that only look at `ticks` (`main_loop`, `pad`), and `LET_TICKS_PASS()` in the computer player's
  `CHECK_TIME`, which has other work to do and so must not sleep.
- The original build defines both as nothing.
- With `--fixed-clock`, time moves by a fixed amount per call, so a run repeats exactly. Tests use it.

## What breaks with a modern compiler

All 64 units compile for 32-bit Windows once the macros are replaced, apart from three small declaration
conflicts **(tested)**. These are the things to watch:

| Problem | What was found | What to do |
|---|---|---|
| Struct layout | All 230 struct types have the same size with the original compiler and with GCC for Windows **(tested)** | Generate a file of size checks, so it stays true |
| Neighbouring variables | Code reaches one variable from another | Solved by the original addresses |
| Initialised data | 348 words of the data are addresses, 31 of them of functions **(tested)** | Data addresses are right as they are. The loader replaces the 31 function addresses with the port's |
| Variables defined in C (reached through `$gp`) | 172 names | They are "common" symbols, so the linker accepts the original address for them **(tested)** |
| Different prototypes in different files | 22 found by link-time checks **(tested)**; 152 calls without a prototype | Checked: what is left differs only in ways that 32-bit x86 ignores (pointer or number, width of a parameter). The one narrow result read as a number, `ArcSine`, is never negative, so its upper bits are right |
| Values never set, functions without a `return` value | 54 "maybe" warnings, 4 missing returns | Checked. Four locals can really be read unset: `LEFTOVER` gives them what the original's register held. In the other cases the conditions rule it out, or nobody reads the result. One is left: `UpdateFightAftermath` without an object, a bug of the original that no run has reached |
| Reading address 0 | Works on the console, crashes on Windows | The interpreter reports each place where the original does it |
| Stack in fast memory | 8 macros, 32 uses | `port/port_stack.h`: the stack stays where it is, as this was only a speed trick. Two places use the free memory below the stack pointer, so they get the address it had in the original |
| Interrupt code | `g_movieFrameDone`, `ticks` | See Time |
| Signed overflow, aliasing | Everywhere | Compile with `-fwrapv -fno-strict-aliasing -fcommon -std=gnu89` |
| String constants | The game writes into them to show a name on two lines ("Cycle Levels"); Windows keeps them read-only | `Memory_Reserve` makes them writable |
| `static` variables | 14 at file level | `FILE_STATIC`: not `static` under `PORT`, so that they get their original addresses |
| `jmp_buf` | 48 bytes in the game, 64 on Windows | Own `setjmp` in `port/setjmp.c` |

The compiler is GCC (MinGW-w64, i686), as the source uses GCC's extensions (`({ ... })`, old `inline`).

### 64 bits, later

macOS, phones and most consoles run only 64-bit programs. For those, the loaded files and the structs
need real 32-bit offset types instead of pointers, unit by unit. To keep that possible, new code in
`port/` never stores an address in a number, and only `memory.c` knows the fixed addresses. Linux
works in 32 bits like Windows, and threads use such a build every day.

## Keeping the matching build exact

- `make` keeps building only the original. The port has its own `port/CMakeLists.txt`.
- The port defines `PORT` and `NON_MATCHING`. Each hardware macro has its port version in the same
  header, under `#ifdef PORT`: `gte.h`, `fixed.h`, `scratch.h`, `include_asm.h`.
- In `src/`, `#ifdef PORT` is a last resort, with a comment that says why. Prefer a macro in a header.
- A change to `src/` or `include/` merges only after `make progress` prints both `byte-exact` lines.
  A port-only change does not need that.
- A real bug in the game keeps its original behaviour, unless it crashes on Windows.

## The 18 parked functions

The original build uses assembly for these; the port uses the C drafts. Each was compared with the original
from the same memory, in play and with altered inputs, by [tools/reference](../tools/reference/README.md).
All behave the same, after one correction. [UNMATCHED.md](UNMATCHED.md#behaviour) lists what ran for each and
the few branches that were read by hand.

After a change to one of them, check it again:
`--check-calls NAME --max-checks 10 --vary 1000 --coverage NAME`.

## Building and testing

Threads work on Linux. Three levels, from fast to complete:

| Level | What runs | Where |
|---|---|---|
| 1. Functions | Port and original side by side on many inputs: coprocessor, mathematics, parked functions | Linux, seconds |
| 2. Lockstep | The whole game without a window, port against original, with the same recorded buttons and a fixed clock. All game memory is compared after each frame. The first difference names the variable and the frame. | Linux, minutes |
| 3. Picture and sound | Screenshots with a software OpenGL driver, sound written to a file | Linux, looked at by a person or thread |

Levels 1 and 2 are one tool, [tools/reference](../tools/reference/README.md).

In lockstep, both sides call the same replacements for Sony's libraries. The interpreter hands a call to a
library address over to the C function in `port/`, so no console, firmware or emulator is needed. Left out of
the comparison: the stack, and function addresses, which are translated first. Lockstep cannot find a mistake
in the shared library replacements, only in the game code. For those, level 3 and Gary's own play
are the check. The interpreter gets its own coprocessor code, so that the two check each other.

The Windows program is built on Linux with MinGW-w64 and runs there under Wine **(tested)**. GitHub
builds it for each pull request and runs the tests that need no disc on real Windows machines. Tests
that need the disc run only in threads, as the game may not be uploaded. The last check of each
milestone is Gary starting it on a Windows PC.

Wine in a cloud container needs `wine`, `wine32:i386` and `wine64`, and an empty environment:
`env -i HOME=/tmp/wh PATH=/usr/bin:/bin wine program.exe`.

## Order of work

| Step | Part | Files it owns | Needs |
|---|---|---|---|
| 1 | **Skeleton**: build files, `PORT` versions of the macros, memory block, symbol addresses, data from the disc, empty libraries. The game links and starts. | `port.h`, `main.c`, `memory.c`, `heap.c`, `setjmp.c`, `port_stack.h`, `CMakeLists.txt`, `tools/port/`, shared headers | done |
| 2a | **Coprocessor** and libgte, with tests | `port/gte.c`, `port/gte_test.c`, `port/port_gte.h` | done |
| 2b | **Interpreter** and function tests, then the lockstep runner | `tools/reference/` | done |
| 2c | **Source clean-up**: prototypes, unset values, missing returns | `src/`, `include/cerberus/` | done |
| 2d | **Platform and disc**: window, controllers, time, file reading | `port/platform.c`, `port/host*`, `port/disc.*` | 1 |
| 2e | **Drawing** | `port/draw_list.c`, `port/render*` | 1 |
| 3 | **First picture**: title screen and menus, no sound | `port/main.c`, fixes | done |
| 4a | **Sound**: mixer, sequencer, XA music | `port/mixer.*`, `port/sequencer.c`, `port/xa.c` | done |
| 4b | **Movies** | `port/movie.c`, `port/movie_decoder.*` | done |
| 4c | **Memory card** | `port/card.c` | 1 |
| 4d | **Parked functions** checked | drafts in `src/` | done |
| 5 | **Playable**: a fight, then a strategy match, in lockstep with the original ([results](#whole-matches)) | fixes everywhere, one owner per area | done |
| 6 | **Release**: settings, disc file chooser, error messages, instructions, zip file | `port/`, README | 5 |

2a to 2e share no files, nor do 4a to 4d, so any three can run at once. Changes to the shared headers go through one
owner, as in [WORKFLOW.md](WORKFLOW.md).

## Whole matches

Checked on 24 December 2026 in lockstep ([tools/reference](../tools/reference/README.md)), with all of the
game's memory compared once a tick:

- 17 strategy matches on 8 of the 12 maps, against the computer at all its levels, to the results screen and
  on to saving and the next match. In 14 of them the computer played both sides (`--computer-plays`), in
  3 the player's buttons were pressed by chance.
- The end of the last map, and saving and loading a match again and again.
- 4 fights of two whole teams outside the strategy mode, with the two hidden characters.

One mistake was found and corrected: a value that the computer player's `PlanTurn` reads before it is set. The
original has whatever is left on its stack there, so in rare cases its computer player may choose another
plan than the port's. After that there was no difference.

All runs together reached 750 of 791 functions and 87% of the instructions. 33 of the other 41 functions are
called by nothing, or only by one of these. The game might reach the other eight: `FinishMove` (a mad warrior's
walk), `SteerShot`, `UpdateSummonPlace`, `PickPointInObject`, `AttachNodeObjects`, `MakeRotationX`,
`SubdivideFlatFace` and `ReturnZeroHandler`, which does nothing.

**The first milestone is step 3**: a window on Windows that shows the title screen and lets you move through
the menus with a keyboard or controller.

The asset formats (M3 in the README) need no separate work first: the game's own code reads them.

## Main risks

| Risk | Why it matters | Plan |
|---|---|---|
| Behaviour that depends on leftovers in registers | Shows up as rare, odd bugs | Lockstep finds them at the frame they happen |
| Drawing is hard to compare exactly | There is no original picture in the repository | Packets are compared exactly by lockstep. Only the last step, packets to pixels, is judged by eye |
| Sound timing and envelopes | Easy to hear, hard to test | Late in the order; compare with recordings of the original |
| Another program's code sits at 0x80000000 | The game could not start | 60 of 60 tries on Windows Server 2022 and 2025 got the addresses **(tested)**. The program takes them first and gives a clear message if it can't |
| Antivirus warnings for a small unsigned 32-bit program | Players may be put off | Say so in the instructions; signing is a later choice |

## The experiments

- All units were compiled with MinGW-w64 for i686, `-m32` and 64-bit GCC. For the 64-bit build, GCC reported 1,458 casts of an address
  to a smaller number, 131 back, and 20 other mix-ups.
- The game linked as a Windows and a Linux program, with empty libraries and all variables at their
  original addresses. It loaded the data from the disc and ran 2,000 rounds of `NextRandom`, `Sine` and
  `VectorAngle`. Under Wine, on Linux and in the interpreter running the original code, the checksum
  was the same.
- A 32-bit test program reserved both address ranges 30 times on each of two real Windows versions.
- The interpreter ran original functions and compiled drafts side by side, as described above. It had no
  coprocessor yet.
- `gte.c` gave the same registers and memory as the instructions of every macro in `gte.h`, and as the
  original code of libgte, on 400,000 random inputs each. They ran in the interpreter with the coprocessor
  of an established emulator (Mednafen), which is not part of this repository. The division was also
  compared for every depth at 13 screen distances.
- `movie_decoder.c` unpacked all 3,949 pictures of the six movies to the same codes as the original's
  `DecDCTvlc` (`tools/port/compare_movie.py`). What the console's decoder chip made of them can't be run here:
  14 pictures of the intro differ from FFmpeg's by 6 steps of 256 at most, 0.4 on average.
- Two calls in the game leave out an argument, which the console's register still holds
  (`UpdateDyingWarrior`, `func_8005D2F0`). Both crashed the port and have a `PORT` version now.
