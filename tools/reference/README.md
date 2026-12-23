# Comparing the port with the original

This tool runs the original's machine code from the player's disc next to the port, and compares all of the
game's memory. It is for development only and is no part of the finished program ([docs/PORT.md](../../docs/PORT.md)).

```
tools/reference/build.sh
build/reference/reference [options] <disc image>
```

It runs on Linux and needs the disc image, so GitHub can't run it. It writes no game data, apart from what a
report shows. The exit code is 0 if both sides are the same, 1 if they differ, 2 if a run could not go on.

## Finding a difference

**1. Lockstep.** The port and the original run in two processes, with the same clock and buttons, and meet
each time that the game waits or asks a library function if something is done (about once a tick).

```
build/reference/reference --stop-after 40000 --random-buttons 7 game.cue
```

The first difference ends the run. The report names the tick, the variables, and the instruction of the
original that last wrote there. 40,000 ticks (5 minutes of play) take about 20 seconds.

**2. Single calls.** Start a few ticks before that difference, with the same buttons:

```
build/reference/reference --check-calls all --from-tick 5445 --stop-after 5452 --random-buttons 7 game.cue
```

Only the original runs now. At each call the process splits, and the copy runs the port's version of that function from
the same memory. The report names the innermost function that differs. "Only the result differs" is
usually a function without a `return` whose result nobody uses, but look at the caller. "Only the coprocessor
differs" matters when a later function goes on with those registers.

**3. Afterwards**, `--keep-going` repairs a difference in the port's memory and goes on to the next one.

For a parked function, `--check-calls NAME --max-checks 100000 --coverage NAME` compares its calls in a whole
run and lists the instructions that the original never reached. `--coverage-file` adds up several runs, and
`--coverage all` then names the functions that none of them reached.

## Buttons

`--random-buttons N` presses buttons on both controllers; each N gives another run, always the same one.
`--buttons FILE` reads lines of a blank (60 a second), a controller, and what is held from then on:

```
600 1 start
610 1
700 1 down cross
```

## What it can't see

- Mistakes in the replacements of Sony's libraries (`port/`, without `gte.c`): both sides call the same C
  functions. libgte is the exception, whose original code is run here.
- What the game never did in the run. Use the coverage.
- Drawing and sound: the drawing packets are compared, not the picture.

Not compared: the original's stack, the computer player's jump buffer, and two saved stack pointers
(`compare.c`). Addresses of the same function or text count as equal.

## Files

| File | What it does |
|---|---|
| `reference.c` | Options, the two processes, the comparison at each meeting |
| `calls.c` | Checks of single calls |
| `interpreter.c` | Runs the machine code; hands library calls to the port; coverage |
| `coprocessor.c` | The coprocessor for the interpreter, written from its published description and not from `port/gte.c` |
| `port_gte.c` | `port/gte.c` with access to its registers |
| `compare.c` | Compares two memories, and names addresses |
| `host.c` | Buttons, in the place of the window |
| `tables.py` | Makes the table of functions from the names in `config/` and the port's debugging information |
