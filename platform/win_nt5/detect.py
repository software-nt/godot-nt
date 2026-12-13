import sys

from drivers.win_legacy.nt import build_helpers as nt_build
from methods import print_error
from platform_methods import validate_arch


def _fail(message):
    print_error(message)
    sys.exit(255)


def is_active():
    return True


def get_name():
    return "Windows NT 5"


def get_supported_arches():
    return ["x86_32", "x86_64", "ia64"]


def can_build():
    return nt_build.can_build(get_supported_arches())


def get_opts():
    from SCons.Variables import BoolVariable

    return [
        (
            "target_win_version",
            "Minimum Windows NT version (auto = 0x0500/2000 for x86_32, 0x0502/XPx64 for x86_64, 0x0501/XP for ia64)",
            "auto",
        ),
        BoolVariable(
            "use_mingw",
            "Use MinGW GCC instead of MSVC (disable for experimental IA64 LLVM builds)",
            '${arch != "ia64"}',
        ),
        ("mingw_prefix", "MinGW-w64 toolchain root (overrides environment discovery)", ""),
        BoolVariable("use_llvm", "Use Microsoft-ABI LLVM for experimental IA64 targets", '${arch == "ia64"}'),
        BoolVariable("use_static_cpp", "Link the compiler runtime statically", True),
        BoolVariable("d3d3_software", "Build the Fixed Function Direct3D 3 software backend (x86_32 only)", False),
        BoolVariable("d3d7", "Build the Fixed Function Direct3D 7 backend (x86_32 only)", '${arch == "x86_32"}'),
        BoolVariable("d3d9", "Build the Fixed Function Direct3D 9 backend", True),
        BoolVariable("opengl1", "Build the Fixed Function OpenGL 1.1 backend", False),
    ] + nt_build.get_msvc_llvm_opts()


def get_flags():
    return nt_build.get_flags("x86_32", opengl3=False)


def get_tools(env):
    return nt_build.get_tools(env)


def configure(env):
    validate_arch(env["arch"], get_name(), get_supported_arches())
    if env["rendering_device"]:
        _fail(f"{env['platform']} supports Fixed Function, Compatibility, or headless rendering.")
    if env["d3d7"] and env["arch"] != "x86_32":
        _fail("Direct3D 7 requires arch=x86_32. Use d3d7=no for x86_64.")
    if env.get("d3d3_software", False) and env["arch"] != "x86_32":
        _fail("Direct3D 3 Software requires arch=x86_32. Use d3d3_software=no for x86_64.")

    # 0x0500 = Windows 2000, 0x0501 = Windows XP 32-bit, 0x0502 = Windows XP x64 Edition / Server 2003.
    # 0x0600 = Windows Vista / Server 2008.
    target_win_version_int = 0x0500
    if env["target_win_version"] == "auto":
        target_win_version_int = {"x86_32": 0x0500, "x86_64": 0x0502, "ia64": 0x0501}[env["arch"]]
        env["target_win_version"] = hex(target_win_version_int)
    else:
        try:
            target_win_version_int = int(env["target_win_version"], 0)
        except ValueError:
            _fail("target_win_version must be 'auto' or a numeric Windows NT version such as 0x0500.")
        if target_win_version_int < 0x0500:
            _fail("Target Windows NT version too low for `win_nt5`. Consider using `platform=win_nt4` instead.")
        elif target_win_version_int < 0x0502 and env["arch"] == "x86_64":
            _fail("The x86_64 architecture requires target_win_version=0x0502 (Windows XP x64 Edition) or newer.")
        elif target_win_version_int < 0x0501 and env["arch"] == "ia64":
            _fail("The ia64 architecture requires target_win_version=0x0501 (Windows XP 64-bit Edition) or newer.")
        elif target_win_version_int >= 0x0601:
            _fail("Target Windows NT version too high for `win_nt5`. Consider using `platform=win_nt6` instead.")
    env["target_win_version_int"] = target_win_version_int
    nt_build.configure(env, target_win_version_int)
