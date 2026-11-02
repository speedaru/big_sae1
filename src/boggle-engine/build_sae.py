#!/usr/bin/env python3
"""Build the SAE L1 deliverable with the professor's Makefile ("build B").

Produces the executables in bin/ (one per apps/*.c) and the intermediate
objects in obj/. This is NOT the CMake build (DLL, dev CLI, unit tests): for
that one use generate.py / build.py.

Examples:
    python3 build_sae.py                  # make            (all executables)
    python3 build_sae.py bin/score        # make bin/score  (one executable)
    python3 build_sae.py --lib            # compile every src/*.c, keep going on errors
    python3 build_sae.py -c -j 4          # make fclean, then make -j 4
"""
import argparse
import shutil
import subprocess
import sys
from pathlib import Path

# the Makefile lives next to this script, run make from there whatever the cwd is
ROOT = Path(__file__).resolve().parent


def find_make():
    for name in ("make", "gmake", "mingw32-make"):
        path = shutil.which(name)
        if path:
            return path
    return None


def lib_objects():
    """obj/<name>.o for every src/*.c, the same files the Makefile's wildcard picks up."""
    return [f"obj/{src.stem}.o" for src in sorted((ROOT / "src").glob("*.c"))]


def run_make(make, make_args, goals):
    cmd = [make, "-C", str(ROOT), *make_args, *goals]
    print(f"Executing: {' '.join(cmd)}\n", flush=True)
    return subprocess.run(cmd).returncode


def main():
    parser = argparse.ArgumentParser(
        description="Build the SAE L1 executables with the professor's Makefile."
    )
    parser.add_argument(
        "targets",
        nargs="*",
        help="make targets (e.g. bin/score, obj/grid.o); default: all",
    )
    parser.add_argument(
        "--lib",
        action="store_true",
        help=(
            "compile every src/*.c into obj/ without linking; useful while apps/ "
            "is incomplete. Implies -k so all compile errors are shown at once"
        ),
    )
    parser.add_argument(
        "-c",
        "--clean",
        action="store_true",
        help="run 'make fclean' (removes obj/ and bin/) before building",
    )
    parser.add_argument(
        "-j",
        "--jobs",
        type=int,
        default=None,
        help="number of parallel jobs",
    )
    parser.add_argument(
        "-k",
        "--keep-going",
        action="store_true",
        help="keep going after an error to report as many as possible",
    )

    args = parser.parse_args()

    make = find_make()
    if make is None:
        print(
            "Error: 'make' not found in PATH (Ubuntu: sudo apt install build-essential).",
            file=sys.stderr,
        )
        return 1

    make_args = []
    if args.jobs is not None:
        make_args.extend(["-j", str(args.jobs)])
    if args.keep_going or args.lib:
        make_args.append("-k")

    goals = list(args.targets)
    if args.lib:
        goals.extend(lib_objects())

    if not goals and not any((ROOT / "apps").glob("*.c")):
        print(
            "Note: apps/ has no .c file yet, so 'make' has no executable to build. "
            "Use --lib to compile the library sources only.\n"
        )

    if args.clean:
        code = run_make(make, [], ["fclean"])
        if code != 0:
            return code

    return run_make(make, make_args, goals)


if __name__ == "__main__":
    sys.exit(main())
