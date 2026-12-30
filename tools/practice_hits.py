#!/usr/bin/env python3
"""Find hits for a fielding practice lesson: ones a given fielder has to catch a given way.

    python tools/practice_hits.py --fielder MARIO --position LEFT_FIELD --catch WALL_JUMP

Tries a grid of hits with pyrio's hit simulation, keeps those where the fielder's easiest catch is
the kind you asked for, and prints a table to paste into a PracticeHit array. Wall jumps and
clambers are also rated by pyrio's wall_play: how often people miss that ball in real games.
See docs/practice_mode.md.

Needs pyrio with geometry.wall_play (pip install projectrio, or PYTHONPATH=<pyrio checkout>/src).
"""
import argparse
import sys
from concurrent.futures import ProcessPoolExecutor

try:
    from pyrio import Character, Hand, PitchType, Position, Stadium, SwingType
    from pyrio.geometry import CatchKind, attempt_catch, wall_play
    from pyrio.sim import HitInputs, HitOverrides, simulate_hit
except ImportError as e:
    sys.exit(f"{e}\nThis needs pyrio with geometry.wall_play. See the top of this file.")

# In fielding practice left-handed Luigi hits every ball from here. With these, pyrio's flight is
# within 0.01 of the game's, every frame to the wall (189 hits checked in the game).
CONTACT = (0.0, 1.18, 0.4)
SIM_CONTACT = (0.0, 1.0, 0.0)
STADIUM = Stadium.MARIO_STADIUM
RATED = (CatchKind.WALL_JUMP, CatchKind.CLAMBER)


def flight(power, vertical, horizontal):
    result = simulate_hit(HitInputs(
        batter=Character.LUIGI, batting_hand=Hand.LEFT, pitcher=Character.MARIO,
        pitch_type=PitchType.CURVE, swing=SwingType.SLAP, batter_x=0.0, ball_x=0.0,
        overrides=HitOverrides(power=power, vertical_angle=vertical, horizontal_angle=horizontal)))
    dx, dy, dz = (c - s for c, s in zip(CONTACT, SIM_CONTACT))
    return [(x + dx, y + dy, z + dz) for x, y, z in result.trajectory]


def rate(job):
    hit, fielder, position, kind = job
    path = flight(*hit)
    catch = attempt_catch(STADIUM, path, fielder, position)
    if catch.kind is not kind:
        return None
    if kind not in RATED:
        return hit, None, None, None
    play = wall_play(STADIUM, path, fielder, position)
    if not play.is_possible:
        return None
    # Someone who sets off 20 frames late and never sprints: a beginner
    slow = wall_play(STADIUM, path, fielder, position, reaction_frames=20, sprint_share=0.0)
    return hit, play.difficulty, len(play.press_frames), len(slow.press_frames)


def spread(rows, count):
    """`count` hits that differ from each other: each next one is the farthest from those chosen."""
    def apart(a, b):
        return abs(a[0][2] - b[0][2]) / 40 + abs(a[0][1] - b[0][1]) / 30
    chosen = rows[:1]
    while len(chosen) < min(count, len(rows)):
        chosen.append(max((r for r in rows if r not in chosen),
                          key=lambda r: min(apart(r, c) for c in chosen)))
    return sorted(chosen, key=lambda r: (r[1] or 0, r[0]))


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--fielder", required=True, type=lambda s: Character[s.upper()])
    ap.add_argument("--position", required=True, type=lambda s: Position[s.upper()])
    ap.add_argument("--catch", required=True, type=lambda s: CatchKind[s.upper()],
                    help=", ".join(k.name for k in CatchKind))
    ap.add_argument("--power", type=int, nargs=3, default=(100, 200, 4), metavar=("FROM", "TO", "STEP"))
    ap.add_argument("--vertical", type=int, nargs=3, default=(100, 640, 20), metavar=("FROM", "TO", "STEP"),
                    help="1024 is straight up")
    ap.add_argument("--horizontal", type=int, nargs=3, metavar=("FROM", "TO", "STEP"),
                    help="1024 is dead centre, less is toward right (default: the position's part of the field)")
    ap.add_argument("--beginner", type=int, default=10,
                    help="wall plays: A presses that must work for a slow fielder (default 10)")
    ap.add_argument("--difficulty", type=float, nargs=2, default=(0, 1), metavar=("FROM", "TO"),
                    help="wall plays: how often people miss it, 0 to 1 (0.5 0.75 is hard)")
    ap.add_argument("--count", type=int, default=10, help="hits in the table (a lesson has 10)")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--all", action="store_true", help="list every hit found too")
    args = ap.parse_args()
    if args.horizontal is None:
        args.horizontal = {Position.LEFT_FIELD: (1220, 1430, 30),
                           Position.RIGHT_FIELD: (600, 810, 30)}.get(args.position, (884, 1164, 40))

    jobs = [((p, v, h), args.fielder, args.position, args.catch)
            for p in range(*args.power) for v in range(*args.vertical)
            for h in range(*args.horizontal)]
    with ProcessPoolExecutor(args.jobs) as pool:
        rows = [r for r in pool.map(rate, jobs, chunksize=32) if r]
    if args.catch in RATED:
        low, high = args.difficulty
        rows = [r for r in rows if r[3] >= args.beginner and low <= r[1] <= high]
    rows.sort(key=lambda r: (r[1] or 0, -(r[3] or 0)))
    print(f"// {len(rows)} of {len(jobs)} hits fit: {args.fielder.name} in {args.position.name}, "
          f"{args.catch.name}")
    for hit, difficulty, presses, slow in (rows if args.all else spread(rows, args.count)):
        note = "" if difficulty is None else (f"   // missed {difficulty:.0%}, "
                                              f"{presses} frames to press A ({slow} if slow)")
        print("    {{ {:3}, {:3}, {:4} }},{}".format(*hit, note))


if __name__ == "__main__":
    main()
