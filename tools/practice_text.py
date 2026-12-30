#!/usr/bin/env python3
"""List the practice mode text, with the id each string is known by.

    python tools/practice_text.py                       every string
    python tools/practice_text.py --find "diving"       only strings containing a word
    python tools/practice_text.py --check "Some text"   how a line of yours compares with the game's

The ids go in Include/Rio/PracticeMode.h's text tables. Reads your own copy of the game: pass
--game, or keep it in the Rio workspace's game/ folder. See docs/practice_mode.md.
"""
import argparse
import struct
import sys
from pathlib import Path

# PracticeScreenFiles[0]: where the practice text sits in ZZZZ.dat (uncompressed)
TEXT_OFFSET, TEXT_SIZE = 0x08F21000, 0x3C98
STRING_COUNT = 168

GLYPHS = ("".join(chr(c) for c in range(0x21, 0x5C)) + "]^?"
          + "abcdefghijklmnopqrstuvwxyz{}~")
CONTROL = {0x4001: "\n", 0x4002: " ", 0x4005: "{reset}", 0x4006: "{pink}", 0x4007: "{gold}",
           0x4008: "{red}", 0x4009: "{green}", 0x400A: "{blue}", 0x402D: "{STICK}",
           0x402E: "{A}", 0x402F: "{B}", 0x4032: "{R}", 0x4039: "", 0x403A: ""}


def find_archive(given):
    if given:
        path = Path(given)
        return path if path.is_file() else path / "files" / "ZZZZ.dat"
    here = Path(__file__).resolve()
    for parent in here.parents:
        path = parent / "game" / "GYQE01" / "files" / "ZZZZ.dat"
        if path.exists():
            return path
    sys.exit("No game found. Pass --game <extracted game folder or ZZZZ.dat>.")


def decode(bank, offset):
    out = []
    while True:
        code, = struct.unpack_from(">H", bank, offset)
        offset += 2
        if code == 0x4000:
            return "".join(out)
        if code in CONTROL:
            out.append(CONTROL[code])
        elif code < len(GLYPHS):
            out.append(GLYPHS[code])
        else:
            out.append("{%04X}" % code)


def read_strings(path):
    with open(path, "rb") as f:
        f.seek(TEXT_OFFSET)
        bank = f.read(TEXT_SIZE)
    count, = struct.unpack_from(">H", bank)
    if count != STRING_COUNT:
        sys.exit(f"{path} doesn't hold the US practice text where it should be.")
    return [decode(bank, o) for o in struct.unpack_from(f">{count}I", bank, 4)]


def width(line):
    """Characters a line takes up: a colour tag is none, a button picture about two."""
    for tag in ("{reset}", "{pink}", "{gold}", "{red}", "{green}", "{blue}"):
        line = line.replace(tag, "")
    for tag in ("{STICK}", "{A}", "{B}", "{R}"):
        line = line.replace(tag, "##")
    return len(line)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", help="extracted game folder, or its ZZZZ.dat")
    ap.add_argument("--find", help="only strings containing this, any case")
    ap.add_argument("--check", help=r"measure your own text against the game's (\n for a new line)")
    args = ap.parse_args()

    strings = read_strings(find_archive(args.game))
    if args.check:
        lines = args.check.replace("\\n", "\n").split("\n")
        widest = max(width(line) for s in strings for line in s.split("\n"))
        tallest = max(s.count("\n") + 1 for s in strings)
        print(f"{len(lines)} lines (the game's longest text has {tallest})")
        for line in lines:
            over = "  <- longer than any line in the game" if width(line) > widest else ""
            print(f"{width(line):3}/{widest}  {line}{over}")
        return
    for i, text in enumerate(strings):
        if not args.find or args.find.lower() in text.lower():
            print(f"0x{i:02X}  " + text.replace("\n", "\n      "))


if __name__ == "__main__":
    main()
