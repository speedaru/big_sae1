import argparse
import subprocess
import sys
import os
from pathlib import Path


BUILD_DIR = str(os.path.join(os.getcwd(), "build"))


def main():
    parser = argparse.ArgumentParser(
        description="Build CMake targets for the boggle-engine project."
    )
    parser.add_argument(
        "-t",
        "--target",
        default="all",
        help=(
            "Target to build (e.g., boggle, boggle_cli, test_trie, test_grid, "
            "test_dictionary; default: all)"
        ),
    )
    parser.add_argument(
        "-c",
        "--clean",
        action="store_true",
        help="Clean build artifacts before building (--clean-first)",
    )
    parser.add_argument(
        "-j",
        "--jobs",
        type=int,
        default=None,
        help="Number of concurrent build jobs",
    )
    parser.add_argument(
        "-v",
        "--verbose",
        action="store_true",
        help="Enable verbose output from the compiler and linker",
    )
    parser.add_argument(
        "--test",
        action="store_true",
        help="Run tests via ctest upon a successful build",
    )

    args = parser.parse_args()

    cmd = ["cmake", "--build", BUILD_DIR]

    if args.target and args.target != "all":
        cmd.extend(["--target", args.target])

    if args.clean:
        cmd.append("--clean-first")

    if args.jobs is not None:
        cmd.extend(["--parallel", str(args.jobs)])

    if args.verbose:
        cmd.append("--verbose")

    print(f"Building target: {args.target}")
    print(f"Executing: {' '.join(cmd)}\n")

    try:
        subprocess.run(cmd, check=True)
    except subprocess.CalledProcessError as e:
        sys.exit(e.returncode)
    except FileNotFoundError:
        print(
            "Error: 'cmake' not found in PATH. Ensure CMake is installed.",
            file=sys.stderr,
        )
        sys.exit(1)

    if args.test:
        test_cmd = ["ctest", "--output-on-failure"]
        print(f"\nRunning tests: {' '.join(test_cmd)}\n")
        try:
            subprocess.run(test_cmd, check=True)
        except subprocess.CalledProcessError as e:
            sys.exit(e.returncode)
        except FileNotFoundError:
            print(
                "Error: 'ctest' not found in PATH. Ensure CTest is installed.",
                file=sys.stderr,
            )
            sys.exit(1)


if __name__ == "__main__":
    main()
