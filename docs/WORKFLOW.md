# Workflow

1. Work is split by area (see `config/units.csv`), not by function. Each area has one owner at a
   time. A unit's source and header belong to the owner of its area.
2. Shared headers (`include/*.h`) and `tools/` have a single owner. If you need a change there, make
   it in a small pull request of its own.
3. Each worker uses its own git worktree and branch:

   ```sh
   git fetch origin main
   git worktree add ../wt-<topic> -b <topic> origin/main
   ```

   Link `disc/` and `.tools/` from a finished checkout. Each worktree needs its own `build/`.
4. Before merging, rebase on `main`, then run `make progress` and `decomp.py rules`. Both must pass.
   GitHub's checks don't rebuild the game, as they have no disc: a change that breaks the build passes them.
   Conflicts in `progress/functions.csv` and the README are solved by running `make progress` again.
5. Check that the commit holds only the files you meant (no links to `disc/` or `.tools/`), then squash-merge.

The matching (pull requests 1 to 104) and the naming (105 to 127) are finished. What is left of each is in
[UNMATCHED.md](UNMATCHED.md) and [NAMES.md](NAMES.md).

## Stopping on a hard function

Stop after about ten real attempts at one function. Keep the best version as a draft, with a comment
that says what differs and what was tried, and go on. Hard functions get their own pass later.

## Nothing from the game

`disc/` and `build/` are ignored by git. Never commit executables, data, disassembly, m2c output with
assembly in it, or long passages of the game's text. A string that a function uses is part of that
function's source and is fine. CI refuses the known file types.
