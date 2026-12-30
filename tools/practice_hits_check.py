#!/usr/bin/env python3
"""Check in the real game that a lesson's hits don't freeze it when nobody catches them.

    <bullpen venv python> tools/practice_hits_check.py "Gecko Codes/Match/Wall Jump Practice.c"

Reads every { power, vertical, horizontal } row in the file (a code, or practice_hits.py's output),
hits each one in the unmodified game's fourth fielding lesson, and lets it drop. In this park a ball
off the top of the wall can fall behind it and freeze the game. Takes about 4 seconds a hit.

Needs Bullpen (the client's Tools/bullpen): run it with that venv's Python. See docs/practice_mode.md.
"""
import argparse
import re
import sys
import tempfile
from pathlib import Path

try:
    from bullpen import Bullpen, menus, symbols
    from bullpen.msb import cond
except ImportError:
    sys.exit("Run this with Bullpen's own Python: see the top of this file.")

PRACTICE = 0x80895FD4                                   # g_Practice
TYPE_CURSOR, LESSON_CURSOR = PRACTICE + 0x199, PRACTICE + 0x19A
HIT_CHOSEN = PRACTICE + 0x1E1                           # hitVariablesSetIndicator
VERTICAL, HORIZONTAL, POWER, FRAMES_SINCE_HIT = 0x1B9A, 0x1B9C, 0x1B9E, 0x1B66   # in g_Ball
FIELDING, DIVING_LESSON = 2, 3


def tap(pen, button, wait=40):
    pen.press(0, [button], frames=3)
    pen.run(frames=wait)


def move_to(pen, cursor, want, button):
    for _ in range(10):
        if pen.read(cursor) == want:
            return
        tap(pen, button)
    sys.exit("The practice menu's cursor never got there.")


def start_lesson(pen):
    """From boot to the moment the fourth fielding lesson picks its first hit."""
    menus.wait_for_main_menu(pen)
    menus.enter_mode(pen, "practice")
    pen.run(frames=600)
    move_to(pen, TYPE_CURSOR, FIELDING, "RIGHT")
    tap(pen, "A", 120)
    move_to(pen, LESSON_CURSOR, DIVING_LESSON, "DOWN")
    tap(pen, "A", 120)
    tap(pen, "START", 60)                               # skip the demonstration
    for _ in range(40):
        if pen.read(HIT_CHOSEN):
            return
        tap(pen, "A")
    sys.exit("The lesson never started.")


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("file", type=Path)
    args = ap.parse_args()
    rows = re.findall(r"\{\s*(\d+),\s*(\d+),\s*(\d+)\s*\}", args.file.read_text(encoding="utf8"))
    if not rows:
        sys.exit(f"No {{ power, vertical, horizontal }} rows in {args.file}.")

    frozen = 0
    with tempfile.TemporaryDirectory() as tmp, Bullpen() as pen:
        start_lesson(pen)
        ball = int(symbols.lookup("g_Ball", pen=pen)[0]["addr"], 16)
        state = Path(tmp) / "lesson.sav"
        pen.save_state(state)
        for power, vertical, horizontal in (map(int, row) for row in rows):
            pen.load_state(state)
            pen.run(frames=2)
            for offset, value in ((POWER, power), (VERTICAL, vertical), (HORIZONTAL, horizontal)):
                pen.write(ball + offset, value, 2)
            pen.run(until=[cond(ball + FRAMES_SINCE_HIT, 1, size=2)], frames=900)
            ended = pen.run(until=[cond(HIT_CHOSEN, 0)], frames=900)["matched"]
            frozen += not ended
            print(f"{{ {power}, {vertical}, {horizontal} }}  {'ok' if ended else 'FREEZES the game'}",
                  flush=True)
    print(f"{len(rows) - frozen} of {len(rows)} are safe")
    sys.exit(bool(frozen))


if __name__ == "__main__":
    main()
