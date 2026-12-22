# Building and working on Crash Bandicoot Revamped Collection

## How it works

The port runs the original game's program from the player's disc. The parts it owns (the frame loop, loading, the wide
picture, the frames in between, saves, options) are C++ that replaces the game's own functions; everything else is
translated to the computer's own instructions as it runs, by [psxport](https://github.com/SomeoneIsWorking/psxport).
Nothing from the game is translated ahead of time or shipped.

`game/` is what the three games share; `titles/crash1/`, `titles/crash2/` and `titles/crash3/` hold what belongs to
one. psxport is the live checkout at `external/psxport`; `run.sh` fetches it when it is missing.

## Run from source

`./run.sh` sets up the Python environment, fetches psxport, builds the game and starts it. It needs `uv`, Git, CMake,
Ninja and a C++20 compiler, and names the install command for anything missing. The disc comes from the game's first
screen, the environment, `.env` (see `.env.example` where there is one) or a `.chd` in the repository's top folder.

## Build

```sh
CC=clang CXX=clang++ uv run --frozen python external/psxport/tools/port/consumer_build.py --build build/agent --target crash_port
```

There are no unit tests: a change is checked in the running game.

## Where things are

- [project-goals.md](project-goals.md): what the port is for
- [project-state.md](project-state.md): what works, feature by feature, with the evidence
- [codemap.md](codemap.md): which file owns what
- [features.md](features.md): where the game joins psxport's features
- [migration.md](migration.md): how guest code came to run at run time
- [re-frontier.md](re-frontier.md): the reverse-engineering steps and their evidence
- [issues/](issues/): open and closed problems
- [plans/](plans/): planned and finished features
- [`external/crash-bandicoot-decomp`](../external/crash-bandicoot-decomp): Crash Bandicoot reverse-engineering notes
- [`external/crash2-decomp`](../external/crash2-decomp): Crash Bandicoot 2 notes
- [`external/crash3-decomp`](../external/crash3-decomp): Crash Bandicoot: Warped notes
