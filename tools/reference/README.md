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
each time that the game waits or asks a library function if something is done. The memory is compared once a tick.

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

`strategy_buttons.py <seed> 1500 > FILE` writes such a file for a strategy match against the computer, which
random buttons alone never start. `--map` and `--opponent` choose another match, `--player save` saves and loads it
again and again, and `--fight N` is a fight of two
teams. The movies are left out, unless `--movies` is given, so the title is there
at once.

## Whole matches

Buttons by chance never bring a match to its end. With `--computer-plays`, the computer plays the other side,
too, and the player's controller works again once somebody has won:

```
strategy_buttons.py 1 1800 --map 6 --opponent 5 --player wait > FILE
build/reference/reference --stop-after 160000 --computer-plays --buttons FILE game.cue
```

A match takes 50,000 to 150,000 ticks. The report says when it begins and who has won. Then come the results,
saving, and the same or the next map. Each run starts with an empty memory card.

The option changes `g_flags` on both sides in the same way, so the code that runs is the game's own. The
original's `PlanTurn` reads a cost that it never set. The interpreter puts the port's value there
(`PLAN_TURN` in `interpreter.c`), as the original's own depends on the calls before.

## Altered calls

A run only reaches what the game does in it. `--vary N` repeats each checked call N times, each time after
altering some of the arguments and of the values in memory that the function reads:

```
build/reference/reference --check-calls GetSheetImage --max-checks 10 --vary 1000 --coverage GetSheetImage game.cue
```

Trials that reach a new part of the function become the start of later ones, so a few thousand usually reach
nearly all of it. `--seed N` gives other ones. A trial in which the original fails or runs for too long doesn't
count. For a function that the game never calls in the run, `--vary-at OTHER` does the trials when OTHER is called.

- A report ends with the changes. `--replay "CHANGES"` makes only that trial again, checks the functions inside
  the call too, and so names the innermost one that differs. It needs the same `--from-tick` and buttons.
- `--replay` with `--vary` starts all trials from the changes, to steer them to a branch: `$a0.4=1` is an
  argument, `800c91e4.2=64` two bytes of memory, all in hexadecimal.
- The inputs are often impossible, so a difference is only a question. These are no mistakes: an index or a
  score outside its table, a variable that the function never set, a function's address read as a number.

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
| `vary.c` | Altered calls |
| `coprocessor.c` | The coprocessor for the interpreter, written from its published description and not from `port/gte.c` |
| `port_gte.c` | `port/gte.c` with access to its registers |
| `compare.c` | Compares two memories, and names addresses |
| `host.c` | Buttons, in the place of the window |
| `match.c` | Follows matches; `--computer-plays` |
| `strategy_buttons.py` | Writes the buttons of a strategy match |
| `tables.py` | Makes the table of functions from the names in `config/` and the port's debugging information |
