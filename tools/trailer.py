#!/usr/bin/env python3
"""Films the takes of the trailer (plan 0072) with psxport's `tools/port/film.py`.

    python3 tools/trailer.py                    every take of the three games, to scratch/film/takes/<name>.mov
    python3 tools/trailer.py c1-wide ...        only these takes
    python3 tools/trailer.py --list

It needs a build in build/agent, the discs (PSXPORT_CRASH1_DISC to PSXPORT_CRASH3_DISC), ffmpeg and a display; the
workspace's `ally.py run` gives all of them. A *moment* is a place reached by a warp and saved as a state; a *take* loads
its moment, so two takes of one moment differ only in their settings and line up picture by picture. Takes with the same
`pair` are filmed again until the player stands at the same place at the end of each.

The games' music is off and their effects are kept (the port's own Music row).
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import time
from collections.abc import Mapping
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "external/psxport/tools/port"))

import film as filming  # noqa: E402

SETTINGS = {"aspect": "1", "fps60": "1", "ires": "0", "PSXPORT_CRASH_MUSIC_VOLUME": "0", "PSXPORT_CRASH3_MUSIC_VOLUME": "0"}
# Each executable's words: the player object, the level that runs (titles/<title>/entry/facts.cpp).
PLAYER = {1: 0x80060DB0, 2: 0x8005F38C, 3: 0x80060A90}
PLACE = {1: 0x80, 2: 0x60, 3: 0x60}  # of the object: x, y, z
LEVEL = {1: 0x80056710, 2: 0x8005F3EC, 3: 0x80060ABC}
FIRST = {1: 0x09, 2: 0x1E, 3: 0x0B}  # a level to stand in while the moments are made
BUTTONS = ("up", "down", "left", "right", "x", "o", "sq", "t", "r1", "r2", "l1", "l2")
BASE = 900  # the frame of the game at which the title screen is left
SETTLE = 4  # game frames between loading a moment and the first picture

Event = tuple[int, str]


@dataclass(frozen=True)
class Moment:
    game: int
    level: int
    wait: int = 100  # game frames, of which one is two pictures, from the level's first to the moment
    prepare: tuple[Event, ...] = ()  # commands, each with the game frames to wait after it
    saved: bool = False  # with an autosave made before, for the title's Continue


@dataclass(frozen=True)
class Take:
    moment: str
    pictures: int  # of the finished take, at 60 a second
    events: tuple[Event, ...] = ()
    start: Mapping[str, str] = field(default_factory=dict)  # settings read when the game starts: a run for each set
    live: Mapping[str, str] = field(default_factory=dict)  # settings changed in the run
    pair: str = ""
    rate: int = 60  # pictures the game shows in a second of its time
    alone: bool = False  # leaves a menu, a changed key or the touch buttons behind: a run of its own


def hold(button: str, begin: int, end: int) -> tuple[Event, ...]:
    return ((begin, f"press {button}"), (end, f"release {button}"))


def paced(events: tuple[Event, ...], share: float) -> tuple[Event, ...]:
    return tuple((round(at * share), line) for at, line in events)


NARROW, AS_IT_WAS, NATIVE = {"aspect": "0"}, {"fps60": "0"}, {"ires": "1"}


def keys(first: int, names: str, every: int = 14) -> tuple[Event, ...]:
    """Taps of the keyboard, one after the other."""
    return tuple((first + index * every, f"key {name} tap") for index, name in enumerate(names.split()))


def menu(downs: int) -> tuple[Event, ...]:
    """The port's menu: the Picture and Gameplay pages, then Controls and V for the action `downs` rows down."""
    look = keys(30, "escape down return", 24) + keys(110, "down " * 5, 18) + keys(220, "backspace down down return", 18)
    look += keys(330, "backspace down return", 18)
    return look + keys(400, "down " * downs, 9) + keys(412 + downs * 9, "return", 1) + keys(460 + downs * 9, "v", 1)


def thumb(last: int) -> tuple[Event, ...]:
    """The touch stick held up from the start to `last`."""
    return ((8, "touch 0 down 330 780"), (12, "touch 0 move 330 720"), (16, "touch 0 move 330 660"), (20, "touch 0 move 330 580"),
            (last, "touch 0 up 330 580"))


UP = (2, "press up")
BEACH = (UP, (60, "tap sq 6"), (228, "tap x 16"), (310, "tap x 20"))
# Past the spiked poles of the first village, found by trying presses from saved states.
HOG = (UP, *hold("left", 262, 282), *hold("x", 322, 342), *hold("right", 322, 342), *hold("right", 362, 402), *hold("x", 382, 402),
       *hold("left", 442, 482), *hold("right", 522, 542), *hold("x", 602, 622), *hold("x", 682, 702), *hold("right", 702, 742))
WOODS = (UP, (186, "tap sq 6"), (252, "tap x 20"))
ROAD = ((2, "press x"), *hold("right", 84, 106), *hold("right", 130, 152))
WALL = (UP,)
LASERS = (UP, (232, "tap sq 6"))
LIVES = {"PSXPORT_INFINITE_LIVES": "1"}
DYING = ((2, "tap t 10"), (60, "press up"), (170, "release up"), (320, "tap t 10"))
JUMP, SPIN = "1658 819", "1363 832"  # the touch buttons

MOMENTS = {
    "beach": Moment(1, 0x09, 190),
    "hog": Moment(1, 0x1E),
    "lab": Moment(1, 0x1B, 0),
    "bridge": Moment(1, 0x16),
    "title": Moment(1, 0x19, 500, saved=True),
    "woods": Moment(2, 0x1E, 100, ((85, "press up"),)),
    "falls": Moment(2, 0x1B, 200),
    "road": Moment(3, 0x15, 150, ((45, "press x"),)),
    "wall": Moment(3, 0x11, 350, ((100, "press up"),)),
    "lasers": Moment(3, 0x1B, 185),
    "meadow": Moment(3, 0x0B, 200),
}
TAKES = {
    "c1-wide": Take("beach", 420, BEACH, pair="beach"),
    "c1-wide-4x3": Take("beach", 420, BEACH, NARROW, pair="beach"),
    "c1-fps-60": Take("hog", 360, HOG, pair="hog"),
    "c1-fps-30": Take("hog", 360, HOG, AS_IT_WAS, pair="hog", rate=30),
    "c1-sharp": Take("lab", 400, pair="lab"),
    "c1-sharp-native": Take("lab", 400, live=NATIVE, pair="lab"),
    "c1-lives-on": Take("bridge", 420, DYING, live=LIVES),
    "c1-lives-off": Take("bridge", 420, DYING),
    "c1-continue": Take("title", 480, ((30, "tap x 6"), (400, "tap x 6"))),
    "c1-speed-3x": Take("hog", 240, ((2, "key 53 down"), *paced(HOG, 1 / 3), (236, "key 53 up")), rate=90),
    "c1-end": Take("beach", 420),
    "c1-touch": Take("beach", 360, (*thumb(350), (60, f"touch 1 tap {SPIN} 8"), (228, f"touch 1 tap {JUMP} 16")), alone=True),
    "c1-menu": Take("beach", 640, menu(8), alone=True),
    "c2-wide": Take("woods", 360, WOODS, pair="woods"),
    "c2-wide-4x3": Take("woods", 360, WOODS, NARROW, pair="woods"),
    "c2-touch": Take("woods", 360, (*thumb(350), (210, f"touch 1 tap {SPIN} 8"), (276, f"touch 1 tap {JUMP} 20")), alone=True),
    "c2-end": Take("falls", 420),
    "c2-menu": Take("woods", 640, menu(9), alone=True),
    "c3-wide": Take("road", 330, ROAD, pair="road"),
    "c3-wide-4x3": Take("road", 330, ROAD, NARROW, pair="road"),
    "c3-tiger": Take("wall", 210, WALL, pair="wall"),
    "c3-tiger-4x3": Take("wall", 210, WALL, NARROW, pair="wall"),
    "c3-sharp": Take("lasers", 360, LASERS, pair="lasers"),
    "c3-sharp-native": Take("lasers", 360, LASERS, live=NATIVE, pair="lasers"),
    "c3-quick": Take("lasers", 540, ((2, "key f5 tap"), *hold("up", 60, 220), (300, "key f9 tap"), (302, "press up"), (530, "tap sq 6"))),
    "c3-end": Take("meadow", 420),
    "c3-menu": Take("road", 640, menu(8), alone=True),
}


def run_of(name: str) -> tuple[int, tuple[tuple[str, str], ...], str]:
    """What two takes must share to be filmed in one run."""
    take = TAKES[name]
    return MOMENTS[take.moment].game, tuple(take.start.items()), name if take.alone else ""


class Stage(filming.Film):
    """One run of one game."""

    states: dict[str, Path] = {}  # by moment, shared by the runs
    ends: dict[str, str] = {}  # by pair

    def __init__(self, game: int, start: Mapping[str, str], out: Path, size: tuple[int, int], port: int) -> None:
        self.takes, self.number, self.scale = out, game, size[0] / 1920
        super().__init__(ROOT / "build/agent/bin/crash_port", out.parent / "runs" / f"crash{game}",
                         disc=os.environ[f"PSXPORT_CRASH{game}_DISC"], settings=SETTINGS | dict(start), size=size, port=port)
        # The base is made at fixed frames of the game, so that every run of this script makes the same moments.
        self.send("pause")
        if (late := self.client.frame()) > BASE:
            raise RuntimeError(f"the game is at frame {late} already")
        self.step(BASE - late)
        self.arrive(FIRST[game])
        self.step(300)
        self.base = self.out / "base.state"
        self.send(f"state save {self.base}")

    def step(self, frames: int) -> None:
        """So many game frames of a paused game."""
        end = self.client.frame() + frames
        if frames > 0:
            self.send(f"step {frames}")
        while self.client.frame() < end:
            time.sleep(0.005)

    def arrive(self, level: int) -> None:
        line = f"warp scene 0x{level:02X}"
        if "ok" not in (reply := self.send(line)):
            raise RuntimeError(f"{line}: {reply}")
        for _ in range(200):
            self.step(10)
            if self.client.word(LEVEL[self.number]) == level and self.client.word(PLAYER[self.number]):
                return
        raise RuntimeError(f"{line}: the level did not begin")

    def release(self) -> None:
        for button in BUTTONS:
            self.send(f"release {button}")

    def moment(self, name: str) -> Path:
        if name not in self.states:
            moment = MOMENTS[name]
            self.send("pause")
            self.send(f"state load {self.base}")
            if moment.saved:
                print(f"[trailer] {name}: {self.send('autosave')}", flush=True)
                self.step(200)
            self.arrive(moment.level)
            self.step(moment.wait)
            for frames, line in moment.prepare:
                self.send(line)
                self.step(frames)
            self.release()
            self.step(2)
            path = self.takes.parent / "runs" / f"{name}.state"
            print(f"[trailer] {name}: {self.send(f'state save {path}')}", flush=True)
            self.states[name] = path
        return self.states[name]

    def place(self) -> str:
        """Where the player's object stands."""
        player = self.client.word(PLAYER[self.number])
        x, _, z = (self.client.word(player + PLACE[self.number] + offset) for offset in (0, 4, 8))
        return f"{x:08X} {z:08X}"

    def placed(self, line: str) -> str:
        """A touch given for 1920x1080, at this film's size."""
        words = line.split()
        if words[0] == "touch":
            words[3:5] = [str(round(int(word) * self.scale)) for word in words[3:5]]
        return " ".join(words)

    def shoot(self, name: str) -> None:
        take = TAKES[name]
        state = self.moment(take.moment)
        if name.endswith("touch"):  # the first touch only brings up the buttons, and they stay
            self.send("play")
            for _ in range(2):
                self.send(self.placed("touch 3 tap 960 330 4"))
                self.wait(60)
        for shift in (0, -1, 1):
            self.send("pause")
            if "loaded" not in (reply := self.send(f"state load {state}")):
                raise RuntimeError(f"{name}: {reply}")
            for key, value in take.live.items():
                self.send(f"setires {value}" if key == "ires" else f"cvar {key} {value}")
            self.step(SETTLE)
            time.sleep(0.5)  # the picture that stood before the load is gone
            share = take.rate / 60
            # At another rate a press can land a game frame off; the next try moves them all by a picture.
            events = [(max(2, round(at * share) + shift * (take.rate != 60)), self.placed(line)) for at, line in take.events]
            pictures = round(take.pictures * share)
            filming.FPS = take.rate
            path = self.take(name, pictures, [(1, "play"), *events, (pictures, "pause")])
            end = self.place()
            print(f"[trailer] {name}: ends at {end}", flush=True)
            self.release()
            for key in take.live:
                self.send(f"setires {SETTINGS['ires']}" if key == "ires" else f"cvar {key}")
            self.send("play")
            if not take.pair or self.ends.setdefault(take.pair, end) == end:
                break
        else:
            print(f"[trailer] {name}: never ended as the first of its pair did", flush=True)
        if take.rate != 60:
            even = path.with_suffix(".even.mov")
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(path), "-vf", "fps=60", "-c:v", "libx264", "-preset", "veryfast",
                            "-crf", "8", "-pix_fmt", "yuv444p", "-c:a", "copy", str(even)], check=True)
            even.replace(path)
        path.replace(self.takes / path.name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes", nargs="*")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--out", type=Path, default=ROOT / "scratch/film/takes")
    parser.add_argument("--size", default="1920x1080", help="a smaller one for a trial")
    parser.add_argument("--port", type=int, default=6140, help="the control port, one for each game that runs at a time")
    options = parser.parse_args()
    wanted = options.takes or list(TAKES)
    if unknown := [name for name in wanted if name not in TAKES]:
        parser.error(f"no such take: {', '.join(unknown)}")
    if options.list:
        for name in wanted:
            print(f"{name:20} {TAKES[name].pictures / 60:4.1f} s  {TAKES[name].moment}")
        return 0
    width, height = map(int, options.size.split("x"))
    out = options.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    for run in sorted({run_of(name) for name in wanted}):
        with Stage(run[0], dict(run[1]), out, (width, height), options.port) as stage:
            for name in wanted:
                if run_of(name) == run:
                    stage.shoot(name)
                    print(f"[trailer] {name}: done", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
