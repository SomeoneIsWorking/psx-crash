#!/usr/bin/env python3
"""Crash spins in Crash 2 and 3 with in-betweens on: a tick that changes his model must not mix the two models' vertices.

    uv run --frozen python tests/pose_model_switch.py [--executable build/agent/bin/crash_port] [2] [3]

Runs each game hidden from its disc (PSXPORT_CRASH2_DISC, PSXPORT_CRASH3_DISC), steps through a standing spin and reads
what the game's own pose fetch put in his block, the model entry and two vertex frames, and what the morph drawer drew of
him (the `morph` log); it draws a pose of one frame only when an in-between mixes it with another. Prints one line a game; exits 1 when a model change was drawn as a mix, or when nothing was checked.
"""

from __future__ import annotations

import argparse
import os
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import trailer  # noqa: E402

SETTLE = 400  # game frames until Crash stands and can be played
SPIN = 30  # game frames that hold a whole spin
PRESS, RELEASE = 2, 5
BLOCK, FRAMES, MODEL = 0x08, 0x20, 0x28  # of the object; of its block (titles/<title>/entry/facts.cpp)
OWN_PAIR = ("2", "2", "0", "0")  # the packet's two frames at the retail weights
STEP = re.compile(r"object 0x([0-9A-F]{8}) quarters (\d) (\d) (\d) (\d)")


def check(game: int, executable: Path) -> bool:
    with tempfile.TemporaryDirectory(dir=ROOT / "scratch") as place, trailer.filming.Film(
            executable, Path(place), disc=os.environ[f"PSXPORT_CRASH{game}_DISC"], settings=trailer.SETTINGS, size=(640, 360),
            port=6350 + game, environment={"PSXPORT_NOPACE": "1", "PSXPORT_DEBUG": "morph"}) as film:
        client, log = film.client, Path(place) / "run.log"

        def step(frames: int) -> None:
            end = client.frame() + frames
            film.send(f"step {frames}")
            while client.frame() < end:
                pass

        def pose() -> tuple[int, bool]:
            block = client.word(client.word(trailer.PLAYER[game]) + BLOCK)
            first, second = client.words(block + FRAMES, 2)
            return client.word(block + MODEL), first == second

        film.send("pause")
        step(max(0, trailer.BASE - client.frame()))
        film.send(f"warp scene 0x{trailer.FIRST[game]:02X}")
        while client.word(trailer.LEVEL[game]) != trailer.FIRST[game] or client.word(trailer.PLAYER[game]) == 0:
            step(10)
        step(SETTLE)
        player, before = client.word(trailer.PLAYER[game]), pose()[0]
        changes = mixed = blended = 0
        for tick in range(SPIN):
            film.send({PRESS: "press sq", RELEASE: "release sq"}.get(tick, "frame"))
            read = log.stat().st_size
            step(1)
            with log.open("rb") as lines:
                lines.seek(read)
                drawn = [found.groups() for found in STEP.finditer(lines.read().decode(errors="replace"))]
            after, one_frame = pose()
            mix = any(int(step[0], 16) == player and (one_frame or step[1:] != OWN_PAIR) for step in drawn)
            changes += after != before
            mixed += after != before and mix
            blended += after == before and mix
            before = after
    print(f"Crash {game}: {changes} model changes, {mixed} drawn as a mix; {blended} other ticks blended")
    return changes >= 2 and mixed == 0 and blended > 0


def main() -> int:
    options = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    options.add_argument("--executable", type=Path, default=ROOT / "build/agent/bin/crash_port")
    options.add_argument("games", nargs="*", type=int, choices=(2, 3), default=[2, 3])
    chosen = options.parse_args()
    return 0 if all([check(game, chosen.executable) for game in chosen.games]) else 1


if __name__ == "__main__":
    sys.exit(main())
