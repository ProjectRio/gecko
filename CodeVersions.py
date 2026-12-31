"""Version numbers and change history for each gecko code.

A code's version lives in its own source file, under the Author line, newest
change first:

    // Author: LittleCoaks
    // Version: 1.1
    //   1.1 (2026-12-23) Clock no longer restarts after a pickoff
    //   1.0 First version

A file with no Version line is at 1.0, so a code gets one the first time it
changes. MAJOR goes up when the game plays differently with the code on, MINOR
for everything else (a fix, a rebuild against new headers).

    python CodeVersions.py check                     # what changed since main?
    python CodeVersions.py bump "Pitch Clock" "What changed"
    python CodeVersions.py bump "Pitch Clock" "What changed" --major
    python CodeVersions.py bump --changed "What changed"  # every code check lists
    python CodeVersions.py list                      # every code's version
    python CodeVersions.py log "Pitch Clock"         # one code's history

`check` compares what the codes COMPILE to, not their source. A shared header or
a CGecko update can change a code whose own file did not move, and that needs a
new version; a comment edit changes nothing for players and does not. Both sides
are built with the same local toolchain, so a different devkitPPC release cannot
look like a change to a code.
"""

import argparse
import datetime
import io
import os
import re
import subprocess
import sys
import tarfile
import tempfile
from concurrent.futures import ThreadPoolExecutor

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
CODES_DIR  = "Gecko Codes"
SOURCE_EXT = (".c", ".asm")
FIRST      = (1, 0)
FIRST_NOTE = "First version"
RELEASE_TAGS = "codes-[0-9]*"       # dated releases, not the rolling codes-latest

CODE_LINE    = re.compile(r"^[0-9A-Fa-f]{8} [0-9A-Fa-f]{8}$")
VERSION_LINE = re.compile(r"^(?://|#)\s*Version\s*:\s*(.*?)\s*$", re.IGNORECASE)
CHANGE_LINE  = re.compile(
    r"^(?://|#)\s+(\d+)\.(\d+)(?:\s+\((\d{4}-\d{2}-\d{2})\))?\s+(\S.*?)\s*$")
AUTHOR_LINE  = re.compile(r"^(?://|#)\s*Author\s*:", re.IGNORECASE)


class VersionError(Exception):
    """A version header is malformed, or a command cannot run."""


def fmt(version: tuple[int, int]) -> str:
    return f"{version[0]}.{version[1]}"


# ==============================================================================
# VERSION HEADERS
# ==============================================================================
def read_text(path: str) -> str:
    with open(path, encoding="utf-8", newline="") as f:     # keep line endings
        return f.read()


def parse_history(text: str, label: str) -> list[dict]:
    """The versions in one source, newest first. Without a Version line, that is
    just the implied 1.0."""
    lines = text.splitlines()
    at = [i for i, line in enumerate(lines) if VERSION_LINE.match(line)]
    if not at:
        return [{"version": FIRST, "date": "", "note": FIRST_NOTE}]
    if len(at) > 1:
        raise VersionError(f"{label}: more than one Version line")

    stated = VERSION_LINE.match(lines[at[0]]).group(1)
    history = []
    for line in lines[at[0] + 1:]:
        m = CHANGE_LINE.match(line)
        if not m:
            break
        history.append({"version": (int(m[1]), int(m[2])),
                        "date": m[3] or "", "note": m[4]})
    if not history:
        raise VersionError(f"{label}: no change listed under the Version line")
    if stated != fmt(history[0]["version"]):
        raise VersionError(f"{label}: says Version {stated}, but its newest "
                           f"change is {fmt(history[0]['version'])}")
    versions = [h["version"] for h in history]
    if versions != sorted(set(versions), reverse=True):
        raise VersionError(f"{label}: changes must run newest to oldest, "
                           "with each version once")
    return history


def add_version(text: str, label: str, note: str, major: bool, date: str) -> tuple[str, str]:
    """`text` with a new version on top of its history, and that version."""
    history = parse_history(text, label)
    old = history[0]["version"]
    new = fmt((old[0] + 1, 0) if major else (old[0], old[1] + 1))
    mark = "#" if label.endswith(".asm") else "//"
    eol = "\r\n" if "\r\n" in text else "\n"
    lines = text.splitlines(keepends=True)
    change = f"{mark}   {new} ({date}) {note}{eol}"

    at = next((i for i, line in enumerate(lines)
               if VERSION_LINE.match(line.rstrip("\r\n"))), None)
    if at is not None:
        lines[at:at + 1] = [f"{mark} Version: {new}{eol}", change]
    else:
        author = next((i for i, line in enumerate(lines) if AUTHOR_LINE.match(line)), None)
        if author is None:
            raise VersionError(f"{label}: has no Author line to put the version under")
        lines[author + 1:author + 1] = [f"{mark} Version: {new}{eol}", change,
                                        f"{mark}   {fmt(old)} {FIRST_NOTE}{eol}"]
    return "".join(lines), new


# ==============================================================================
# CODES
# ==============================================================================
def find_codes(root: str) -> dict[str, str]:
    """Code name -> source path relative to `root`. CGecko names a code after its
    file, so moving one to another folder keeps its identity."""
    codes: dict[str, str] = {}
    for folder, _, files in os.walk(os.path.join(root, CODES_DIR)):
        for file in sorted(files):
            name, ext = os.path.splitext(file)
            if ext not in SOURCE_EXT or file.endswith(".rewritten.c"):
                continue
            rel = os.path.relpath(os.path.join(folder, file), root).replace("\\", "/")
            if name in codes:
                raise VersionError(f"two codes are named '{name}': {codes[name]} and {rel}")
            codes[name] = rel
    return dict(sorted(codes.items()))


def history_of(root: str, rel: str) -> list[dict]:
    return parse_history(read_text(os.path.join(root, rel)), rel)


def version_of(root: str, rel: str) -> str:
    return fmt(history_of(root, rel)[0]["version"])


def pick_code(codes: dict[str, str], wanted: str) -> str:
    """A code by name or path, whatever the case."""
    stem = os.path.splitext(os.path.basename(wanted.replace("\\", "/")))[0].lower()
    for name in codes:
        if name.lower() in (wanted.lower(), stem):
            return name
    close = [n for n in codes if stem in n.lower()]
    hint = f" Did you mean: {', '.join(close[:5])}?" if close else ""
    raise VersionError(f"no code named '{wanted}'.{hint}")


# ==============================================================================
# COMPARING BUILDS
# ==============================================================================
def git(*args: str, cwd: str = SCRIPT_DIR) -> bytes:
    result = subprocess.run(["git", *args], cwd=cwd, capture_output=True)
    if result.returncode != 0:
        raise VersionError(f"git {' '.join(args)}: "
                           f"{result.stderr.decode(errors='replace').strip()}")
    return result.stdout


def git_ok(*args: str, cwd: str = SCRIPT_DIR) -> bool:
    return subprocess.run(["git", *args], cwd=cwd, capture_output=True).returncode == 0


def last_release() -> str | None:
    """The newest dated release that HEAD contains."""
    tags = git("tag", "--list", RELEASE_TAGS, "--merged", "HEAD",
               "--sort=-creatordate").decode().split()
    return tags[0] if tags else None


def resolve_base(base: str | None) -> str:
    """The commit to compare with: where this branch left main, unless told."""
    if base is None:
        base = next((r for r in ("upstream/main", "origin/main", "main")
                     if git_ok("rev-parse", "--verify", "--quiet", r)), None)
        if base is None:
            raise VersionError("no main branch to compare with; pass --base")
    return git("merge-base", base, "HEAD").decode().strip()


def unpack(archive: bytes, dest: str) -> None:
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        tar.extractall(dest)


def export_tree(commit: str, dest: str) -> None:
    """Write `commit` and the CGecko it used to `dest`."""
    unpack(git("archive", commit), dest)
    cgecko = os.path.join(SCRIPT_DIR, "CGecko")
    if not os.path.exists(os.path.join(cgecko, ".git")):
        raise VersionError("CGecko is missing: git submodule update --init")
    pinned = git("rev-parse", f"{commit}:CGecko").decode().strip()
    if not git_ok("cat-file", "-e", f"{pinned}^{{commit}}", cwd=cgecko):
        git("fetch", "--quiet", "origin", pinned, cwd=cgecko)
    unpack(git("archive", pinned, cwd=cgecko), os.path.join(dest, "CGecko"))


def build_all(root: str, codes: dict[str, str]) -> dict[str, list[str] | None]:
    """Code name -> the gecko lines it compiles to, or None if it won't build."""
    cgecko = os.path.join(root, "CGecko", "cgecko.py")
    env = dict(os.environ, PYTHONUTF8="1")

    def build(name: str) -> list[str] | None:
        with tempfile.TemporaryDirectory() as tmp:
            ini = os.path.join(tmp, "code.ini")
            result = subprocess.run(
                [sys.executable, cgecko, "--no-launch", "--ini", ini,
                 os.path.join(root, codes[name])],
                stdin=subprocess.DEVNULL, capture_output=True, env=env)
            if result.returncode != 0 or not os.path.isfile(ini):
                return None
            with open(ini, encoding="utf-8", errors="replace") as f:
                return [s.upper() for s in map(str.strip, f) if CODE_LINE.match(s)]

    with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        return dict(zip(codes, pool.map(build, codes)))


def compare(commit: str) -> dict[str, list]:
    """What differs between `commit` and the working tree. Raises on a malformed
    version header, before spending time on a build."""
    new_codes = find_codes(SCRIPT_DIR)
    new = {n: history_of(SCRIPT_DIR, rel) for n, rel in new_codes.items()}

    with tempfile.TemporaryDirectory() as tmp:
        export_tree(commit, tmp)
        old_codes = find_codes(tmp)
        old = {n: history_of(tmp, rel) for n, rel in old_codes.items()}
        old_built = build_all(tmp, old_codes)
    new_built = build_all(SCRIPT_DIR, new_codes)

    result: dict[str, list] = {
        "added":    [n for n in new if n not in old],
        "removed":  [n for n in old if n not in new],
        "bumped":   [],     # (name, old version, new history entries)
        "unbumped": [],     # compiled output changed, version did not
        "lowered":  [],
        "broken":   [n for n in new if new_built[n] is None],
        "unknown":  [],     # did not build before, so nothing to compare
    }
    for name in new:
        if name not in old or new_built[name] is None:
            continue
        was, now = old[name][0]["version"], new[name][0]["version"]
        if now < was:
            result["lowered"].append((name, was, now))
        elif now > was:
            result["bumped"].append(
                (name, was, [h for h in new[name] if h["version"] > was]))
        elif old_built[name] is None:
            result["unknown"].append(name)
        elif old_built[name] != new_built[name]:
            result["unbumped"].append(name)
    return result


def release_notes(diff: dict[str, list]) -> str:
    out = []
    if diff["bumped"]:
        out += ["### Changed", ""]
        for name, was, changes in diff["bumped"]:
            out.append(f"- **{name}** {fmt(was)} → {fmt(changes[0]['version'])}")
            out += [f"  - {fmt(c['version'])}: {c['note']}" for c in changes]
        out.append("")
    if diff["added"]:
        out += ["### New", ""]
        out += [f"- **{n}**" for n in diff["added"]] + [""]
    if diff["removed"]:
        out += ["### Removed", ""]
        out += [f"- **{n}**" for n in diff["removed"]] + [""]
    return "\n".join(out)


# ==============================================================================
# COMMANDS
# ==============================================================================
def write_output(key: str, value: str) -> None:
    """Hand a result to later GitHub Actions steps."""
    if os.environ.get("GITHUB_OUTPUT"):
        with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as f:
            f.write(f"{key}={value}\n")


def write_notes(path: str | None, text: str) -> None:
    if path:
        os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)


def cmd_check(args) -> int:
    base = args.base
    if args.since_release:
        base = last_release()
        if base is None:
            for rel in find_codes(SCRIPT_DIR).values():
                history_of(SCRIPT_DIR, rel)
            print("No dated release yet: this one will be the starting point.")
            write_notes(args.notes, "The first dated release. Later ones list "
                                    "what changed since the one before.\n")
            write_output("changed", "true")
            return 0

    commit = resolve_base(base)
    print(f"Comparing with {base or 'main'} ({commit[:8]})...", flush=True)
    diff = compare(commit)

    notes = release_notes(diff)
    print(notes or "No new versions.")
    write_notes(args.notes, notes)
    write_output("changed", "true" if notes else "false")

    # Not an error: a pull request that repairs the build has nothing to be
    # compared with, and must still be able to merge.
    if diff["unknown"]:
        print(f"WARNING: {len(diff['unknown'])} code(s) did not build at "
              f"{commit[:8]}, so changes to them were NOT checked: "
              f"{', '.join(diff['unknown'])}")
    if diff["broken"]:
        print(f"ERROR: {len(diff['broken'])} code(s) do not build: "
              f"{', '.join(diff['broken'])}")
    for name, was, now in diff["lowered"]:
        print(f"ERROR: {name} went back from {fmt(was)} to {fmt(now)}. "
              "To undo a change, publish the old code as a new version.")
    if diff["unbumped"]:
        print(f"ERROR: {len(diff['unbumped'])} code(s) compile differently but "
              "have no new version:")
        for name in diff["unbumped"]:
            print(f"  {name}")
        print('Give each one a version:  python CodeVersions.py bump "<code>" "<what changed>"'
              '\n(add --major if the game plays differently), or all of them at once:'
              '\n                          python CodeVersions.py bump --changed "<what changed>"')
    return 1 if diff["broken"] or diff["lowered"] or diff["unbumped"] else 0


def cmd_bump(args) -> int:
    codes = find_codes(SCRIPT_DIR)
    if args.changed:
        if len(args.words) != 1:
            raise VersionError('use: bump --changed "What changed"')
        names, note = compare(resolve_base(args.base))["unbumped"], args.words[0]
        if not names:
            print("No code needs a new version.")
    else:
        if len(args.words) != 2:
            raise VersionError('use: bump "<code>" "What changed"')
        names, note = [pick_code(codes, args.words[0])], args.words[1]

    note = " ".join(note.split())
    if not note:
        raise VersionError("say what changed")
    today = datetime.date.today().isoformat()
    for name in names:
        path = os.path.join(SCRIPT_DIR, codes[name])
        text, new = add_version(read_text(path), codes[name], note, args.major, today)
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(text)
        print(f"{name} is now {new}")
    return 0


def cmd_list(_args) -> int:
    for name, rel in find_codes(SCRIPT_DIR).items():
        print(f"{version_of(SCRIPT_DIR, rel):>6}  {name}")
    return 0


def cmd_log(args) -> int:
    codes = find_codes(SCRIPT_DIR)
    name = pick_code(codes, args.code)
    print(name)
    for h in history_of(SCRIPT_DIR, codes[name]):
        print(f"  {fmt(h['version']):>5}  {h['date'] or '-':<10}  {h['note']}")
    return 0


def main() -> int:
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8")

    parser = argparse.ArgumentParser(
        description="Version numbers and change history for each gecko code.")
    sub = parser.add_subparsers(dest="command", required=True)

    p = sub.add_parser("check", help="Find codes that changed without a new version.")
    p.add_argument("--base", help="Commit to compare with (default: main).")
    p.add_argument("--since-release", action="store_true",
                   help="Compare with the last dated release instead.")
    p.add_argument("--notes", metavar="FILE", help="Write the changes as Markdown.")
    p.set_defaults(run=cmd_check)

    p = sub.add_parser("bump", help="Give a code a new version.")
    p.add_argument("words", nargs="+", metavar="CODE NOTE",
                   help="The code's name and what changed (only the note with --changed).")
    p.add_argument("--major", action="store_true",
                   help="The game plays differently with the code on.")
    p.add_argument("--changed", action="store_true",
                   help="Every code that changed and has no new version yet.")
    p.add_argument("--base", help="With --changed: commit to compare with (default: main).")
    p.set_defaults(run=cmd_bump)

    p = sub.add_parser("list", help="Show every code's version.")
    p.set_defaults(run=cmd_list)

    p = sub.add_parser("log", help="Show one code's history.")
    p.add_argument("code")
    p.set_defaults(run=cmd_log)

    args = parser.parse_args()
    try:
        return args.run(args)
    except VersionError as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
