"""Build helpers shared by Windows targets."""

import re
import subprocess
import sys


def fail(message):
    print(f"ERROR: {message}", file=sys.stderr)
    sys.exit(255)


def validate_mingw_runtime(env, compiler):
    """Reject known pre-UCRT runtimes for arm64 MinGW builds."""
    if env["arch"] != "arm64":
        return
    # MinGW identifies UCRT as 0xE00 (Visual C++ 14 / Visual Studio 2015 / Windows 10 era).
    # Reject older versions. Allow all newer runtimes to reach the normal build checks.
    try:
        macros = subprocess.check_output(
            [compiler, "-dM", "-E", "-x", "c++", "-"],
            input=(
                "#include <_mingw.h>\n"
                "#if defined(__MSVCRT_VERSION__) && __MSVCRT_VERSION__ < 0xE00\n"
                "#define GODOT_MINGW_LEGACY_CRT 1\n"
                "#endif\n"
            ),
            env=env["ENV"],
            text=True,
            stderr=subprocess.STDOUT,
            timeout=15,
        )
    except (OSError, subprocess.SubprocessError) as error:
        fail(f"Cannot determine the MinGW runtime using {compiler}: {error}")
    if re.search(r"^#define GODOT_MINGW_LEGACY_CRT[ \t]+1$", macros, re.MULTILINE):
        fail(
            "Legacy MSVCRT is not supported for arm64 MinGW builds. Use an LLVM-MinGW UCRT toolchain and set "
            "mingw_prefix or MINGW_LLVM_ARM64_PREFIX to its root."
        )
