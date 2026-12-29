# What has no name yet

The naming pass was closed on 23 December 2026 (pull requests 105 to 127). The rules are in
[AGENTS.md](../AGENTS.md#names-and-layout): a thing keeps its address name when the code does not say what it
is for. This is what kept one, so that nobody has to find out again.

## How far to trust the names

- An uncertain name has `/* Name guessed. */` at its definition or declaration.
- In the combat code, 278 names of functions and variables were checked against the code afterwards. Five were
  wrong and are corrected. `fighters`, `shots` and `object_update` were read in full for that, and only the start
  and end of long functions in the other ten files. Struct members were not checked, nor were the other areas.
- The characters of the strategy mode are named after their special power (`Maddener`, `Blaster`,
  `Overloader`, `BarrierMaker`), which `g_powers` tells.

## Functions

46 of 796.

| Unit | Functions | Why |
|---|---|---|
| `weapons` | `func_80040340`, `func_80043434`, `func_80043450`, `func_800434E8`, `func_80043518`, `func_800436B0`, `func_800436DC`, `func_80043788`, `func_800437C4`, `func_800437FC`, `func_80043834`, `func_8004386C`, `func_800442D8`, `func_800443A4` | Mostly small readers of struct members whose meaning is not known |
| `map_board` | `func_8003A648`, `func_8003BF1C`, `func_8003C714`, `func_8003D828`, `func_8003F760`, `func_8004001C` | The same |
| `shots` | `func_80045930`, `func_80046A70`, `func_80046AE4` | The same |
| `object_update` | `func_8004E054`, `func_8004F21C` | Purpose not clear |
| `game_turn` | `func_8005A640`, `func_8005BAC0` | Purpose not clear |
| `computer_fighter` | `func_8002C9FC` | Purpose not clear |
| `fighters` | `func_800582E4` | Purpose not clear |
| `u_80034748` | `func_80034748`, `func_80034750`, `func_800351FC`, `func_800363F8` | The first three are empty; the last returns an unknown byte |
| `u_8005CCB0` | `func_8005D2F0`, `func_8005D8BC`, `func_8005D8DC`, `func_8005DB14`, `func_8005DC6C` | Purpose not clear |
| `image_sheets` | `func_800401DC`, `func_8004020C`, `func_8004029C`, `func_800402C4` | Purpose not clear |
| `u_8009D798` | `func_8009D798`, `func_8009D7E8` | Purpose not clear |
| `movie`, `package_file` | `func_8009794C`, `func_8009D0B4` | Purpose not clear |

## Source files

These hold several unrelated things, so no one name fits. Their boundaries may be wrong, too.

| Unit | What is in it |
|---|---|
| `u_8001D088` | The view test and trails |
| `u_80034748` | Animated palettes and sheets, model animation, moving over the ground, measuring text |
| `u_80038610`, `u_800386AC` | Freeing scene data; the list of stages; marking what a light reaches |
| `u_8005CCB0` | Sound effects, controllers, event objects, the common files |
| `u_8005E2E4` | Pause menu, view set-up, the Transporter, choosing characters |
| `u_800634F0` | Panels of the select screen and the map; Dasher, Charger, Shrinker, Hopper and Carrier |
| `u_80071BFC` | Blaster, Leaper, Diver and Overloader; status marks, income, barriers, map assets |
| `u_80083BBC` | Swallower, Maddener and BarrierMaker |
| `u_8009D798` | Two small functions without a name |
| `u_8009D838` | Rotation matrices, splitting faces, and how the computer player scores its moves |

`computer_fighter` also holds the playback of animations (`GetKeyBlend` to `SetAnimFrame`), so its name covers
only a part of it. The headers `u_800539F8.h`, `u_8009AE98.h` and `u_8009B4E0.h` outlived the units they were
made for.

## Variables and struct members

- 80 `D_` names are left in `src/` and `include/`. About 15 of them are strings of `map_powers`.
- `D_8001C26C`, the free part of the scratchpad, can't be renamed: it is an `INCLUDE_RODATA` symbol, and the
  build breaks.
- `unkXX` members: most are in `include/object.h`, then `u_8009AE98.h` (the packed files), `include/world.h`
  and `include/strategy.h`. Some of those in `world.h` are padding (`Sector.unk00`, `FaceLink.unk00`).

## Using the rename tool

Rename with `tools/rename.py`, which takes a list and does every file at once (`rename.py --help`
shows the forms: functions, globals, `Struct.member` and units), then run `make progress`. It adds a
renamed function or global to `config/<target>/symbols.game.txt` as `name = 0xADDRESS;`, so the
address stays findable: notes and older commits refer to addresses. A unit keeps its address in
`config/<target>/splat.yaml`. A comment at a definition no longer needs to repeat the name.

It does most of the work, but:

- It refuses the whole list of functions and variables if one new name is already used, or an old one is not
  found. Members are renamed first, so they may be done by then. Read what it prints.
- Inside a macro it can rename a member of the same name of another struct: it once changed `Object.unk40` in
  `IS_LEAVING` for `Light.unk40`. `make progress` catches that. What it can't decide, it lists as "fix by hand".
- It can't rename members that are pointers to functions. A member named like a macro's parameter (`anim`)
  breaks the build.
- It also changes the examples in AGENTS.md and MATCHING.md. Put those back.
- A unit must not have the name of a data file (`messages`). After a unit is renamed, delete
  `build/cerberus/asm`, or run `rm -rf build` and `make extract` again: old files there hide mistakes.
- It moves files with `git mv`, so undo a trial with `git reset --hard`.
- Two people renaming at once: don't solve the conflicts. Go back to `origin/main` and run the list again.
