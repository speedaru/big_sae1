import argparse
import subprocess
import sys
import os
from pathlib import Path


CMAKE_LISTS_DIR = str(Path(__file__).parent)
BUILD_DIR = str(os.path.join(os.getcwd(), "build"))


def main():
    parser = argparse.ArgumentParser(
        description="Configure CMake build directory using Ninja."
    )
    parser.add_argument(
        "-t",
        "--type",
        choices=["Debug", "Release", "RelWithDebInfo", "MinSizeRel"],
        default="Debug",
        help="Build type (default: Debug)",
    )
    parser.add_argument(
        "-r",
        "--release",
        action="store_true",
        help="Quick toggle to build in Release mode",
    )

    args = parser.parse_args()
    build_type = "Release" if args.release else args.type

    cmd = [
        "cmake",
        "-S",
        CMAKE_LISTS_DIR,
        "-B",
        BUILD_DIR,
        "-G",
        "Ninja",
        f"-DCMAKE_BUILD_TYPE={build_type}",
        "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
    ]

    print(f"Configuring build type: {build_type}")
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


if __name__ == "__main__":
    main()
