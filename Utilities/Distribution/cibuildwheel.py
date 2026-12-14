#!/usr/bin/env python3
"""Build the SimpleITK Python wheels with cibuildwheel on Linux, macOS or Windows.

The environment mirrors the "python-wheels" job in .github/workflows/Package.yml;
build selection, tests and the manylinux images come from [tool.cibuildwheel]
in pyproject.toml.

ccache and the CMake build tree live in a persistent cache directory shared by
every wheel identifier, so ITK is compiled once and reused by the other Python
versions and by later invocations of this script.

Arguments after "--" are passed to cibuildwheel unchanged.
"""

from __future__ import annotations

import argparse
import os
import shlex
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

DEFAULT_BUILD = "cp311-* cp314t-* cp315t-*"
DEFAULT_SKIP = "*-manylinux_i686 *-musllinux*"
DEFAULT_CIBW_VERSION = "4.2.0"
DEFAULT_CCACHE_MAXSIZE = "10G"
CCACHE_SLOPPINESS = "include_file_mtime,include_file_ctime,pch_defines,time_macros"
CCACHE_CMAKE_DEFINES = "CMAKE_C_COMPILER_LAUNCHER=ccache;CMAKE_CXX_COMPILER_LAUNCHER=ccache"

PLATFORMS = {"linux": "linux", "darwin": "macos", "win32": "windows", "cygwin": "windows"}


@dataclass
class Config:
    platform: str
    src_dir: Path
    output_dir: Path
    cache_dir: Path
    build: str
    archs: str | None
    run_tests: bool
    use_ccache: bool
    cibw_version: str

    @property
    def ccache_dir(self) -> Path:
        return self.cache_dir / "ccache"

    @property
    def build_dir(self) -> Path:
        return self.cache_dir / "build"


def source_dir() -> Path:
    here = Path(__file__).resolve().parent
    top = subprocess.run(
        ["git", "rev-parse", "--show-toplevel"],
        cwd=here,
        check=True,
        capture_output=True,
        text=True,
    ).stdout.strip()
    return Path(top)


def default_cache_dir() -> Path:
    base = os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache"
    return Path(base) / "SimpleITK-cibuildwheel"


def parse_args(argv: list[str]) -> tuple[argparse.Namespace, list[str]]:
    if "--" in argv:
        split = argv.index("--")
        argv, extra = argv[:split], argv[split + 1 :]
    else:
        extra = []

    parser = argparse.ArgumentParser(
        description=__doc__.split("\n\n")[0],
        epilog="Arguments after '--' are passed to cibuildwheel.",
    )
    parser.add_argument(
        "-b",
        "--build",
        default=os.environ.get("CIBW_BUILD", DEFAULT_BUILD),
        help="CIBW_BUILD selector (default: %(default)r)",
    )
    parser.add_argument(
        "-p",
        "--platform",
        choices=sorted(set(PLATFORMS.values())),
        help="target platform (default: this host); 'linux' builds in docker on any host",
    )
    parser.add_argument(
        "-a",
        "--archs",
        default=os.environ.get("CIBW_ARCHS"),
        help="architectures to build for this platform (default: native)",
    )
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        help="wheel output directory (default: <source>/wheelhouse)",
    )
    parser.add_argument(
        "-c",
        "--cache-dir",
        type=Path,
        default=default_cache_dir(),
        help="ccache and build-tree cache (default: %(default)s)",
    )
    parser.add_argument("--no-test", action="store_true", help="skip testing the built wheels")
    parser.add_argument("--no-ccache", action="store_true", help="do not use ccache")
    parser.add_argument(
        "--clean",
        action="store_true",
        help="remove the build tree (not ccache) before building",
    )
    parser.add_argument(
        "-l",
        "--list",
        action="store_true",
        help="print the build identifiers and exit",
    )
    parser.add_argument(
        "--cibw-version",
        default=os.environ.get("CIBW_VERSION", DEFAULT_CIBW_VERSION),
        help="cibuildwheel version to install if not found (default: %(default)s)",
    )
    return parser.parse_args(argv), extra


def make_config(args: argparse.Namespace) -> Config:
    try:
        platform = args.platform or PLATFORMS[sys.platform]
    except KeyError:
        sys.exit(f"Unsupported platform: {sys.platform}")

    src_dir = source_dir()
    use_ccache = not args.no_ccache
    # The Linux container installs the compiler cache itself.
    if use_ccache and platform != "linux" and shutil.which("ccache") is None:
        print("ccache not found on PATH; building without it.", file=sys.stderr)
        use_ccache = False

    return Config(
        platform=platform,
        src_dir=src_dir,
        output_dir=(args.output or src_dir / "wheelhouse").resolve(),
        cache_dir=args.cache_dir.resolve(),
        build=args.build,
        archs=args.archs,
        run_tests=not args.no_test,
        use_ccache=use_ccache,
        cibw_version=args.cibw_version,
    )


def find_cibuildwheel(cfg: Config) -> list[str]:
    """Return the command to run cibuildwheel, installing it with uv if needed."""
    override = os.environ.get("CIBUILDWHEEL")
    if override:
        return shlex.split(override)
    found = shutil.which("cibuildwheel")
    if found:
        return [found]

    uv = shutil.which("uv")
    if uv is None:
        sys.exit("cibuildwheel not found and uv is not available to install it.")

    venv = cfg.cache_dir / f"venv-cibuildwheel-{cfg.cibw_version}"
    bin_dir = venv / ("Scripts" if cfg.platform == "windows" else "bin")
    exe = bin_dir / ("cibuildwheel.exe" if cfg.platform == "windows" else "cibuildwheel")
    if not exe.exists():
        subprocess.run([uv, "venv", "--quiet", str(venv)], check=True)
        subprocess.run(
            [uv, "pip", "install", "--quiet", "--python", str(venv), f"cibuildwheel=={cfg.cibw_version}"],
            check=True,
        )
    return [str(exe)]


def ccache_settings(use_ccache: bool) -> dict[str, str]:
    if not use_ccache:
        return {}
    return {
        "CCACHE_NOHASHDIR": "1",
        "CCACHE_MAXSIZE": os.environ.get("CCACHE_MAXSIZE", DEFAULT_CCACHE_MAXSIZE),
        "CCACHE_COMPRESS": "1",
        "CCACHE_SLOPPINESS": CCACHE_SLOPPINESS,
    }


def worktree_version(cfg: Config) -> dict[str, str]:
    """Version override for sources in a git worktree.

    A worktree's .git file points outside the source tree, so inside the
    container setuptools-scm cannot find the repository. Compute the version
    on the host and pass it in instead.
    """
    if not (cfg.src_dir / ".git").is_file():
        return {}
    uv = shutil.which("uv")
    if uv is None:
        print("Source is a git worktree and uv is unavailable to compute its version.", file=sys.stderr)
        return {}
    version = subprocess.run(
        [uv, "tool", "run", "--from", "setuptools-scm", "setuptools-scm"],
        cwd=cfg.src_dir,
        check=True,
        capture_output=True,
        text=True,
    ).stdout.strip()
    return {"SETUPTOOLS_SCM_PRETEND_VERSION": version}


def linux_environment(cfg: Config) -> dict[str, str]:
    """Settings for the manylinux container.

    The host cache directories are mounted at fixed container paths so the
    build tree and ccache persist across every wheel identifier.
    """
    env = {
        "CIBW_CONTAINER_ENGINE": (
            f"docker; create_args: --volume {cfg.ccache_dir}:/ccache --volume {cfg.build_dir}:/build"
        ),
    }
    container_env = {"SKBUILD_BUILD_DIR": "/build"}
    if cfg.use_ccache:
        env["CIBW_BEFORE_ALL_LINUX"] = "yum install -y ccache"
        container_env = {
            "CCACHE_DIR": "/ccache",
            **ccache_settings(True),
            **container_env,
            "SKBUILD_CMAKE_DEFINE": f'"{CCACHE_CMAKE_DEFINES}"',
        }
    env["CIBW_ENVIRONMENT_LINUX"] = " ".join(f"{k}={v}" for k, v in container_env.items())

    version_env = worktree_version(cfg)
    if version_env:
        env["CIBW_ENVIRONMENT_PASS_LINUX"] = " ".join(version_env)
        env.update(version_env)
    return env


def native_environment(cfg: Config) -> dict[str, str]:
    """Settings for macOS and Windows, where the build inherits this environment."""
    env = {"SKBUILD_BUILD_DIR": cfg.build_dir.as_posix()}
    if cfg.use_ccache:
        env["CCACHE_DIR"] = cfg.ccache_dir.as_posix()
        env.update(ccache_settings(True))
        env["SKBUILD_CMAKE_DEFINE"] = CCACHE_CMAKE_DEFINES
    return env


def build_environment(cfg: Config) -> dict[str, str]:
    env = {"CIBW_BUILD": cfg.build, "CIBW_SKIP": DEFAULT_SKIP}
    if cfg.archs:
        env[f"CIBW_ARCHS_{cfg.platform.upper()}"] = cfg.archs
    if not cfg.run_tests:
        env["CIBW_TEST_SKIP"] = "*"
    if cfg.platform == "linux":
        env.update(linux_environment(cfg))
    else:
        env.update(native_environment(cfg))
    return env


def print_ccache_stats(cfg: Config) -> None:
    ccache = shutil.which("ccache")
    if cfg.use_ccache and ccache:
        env = {**os.environ, "CCACHE_DIR": str(cfg.ccache_dir)}
        subprocess.run([ccache, "--show-stats"], env=env, check=False)


def main(argv: list[str] | None = None) -> int:
    args, extra = parse_args(sys.argv[1:] if argv is None else argv)
    cfg = make_config(args)

    if args.clean:
        shutil.rmtree(cfg.build_dir, ignore_errors=True)
    cfg.ccache_dir.mkdir(parents=True, exist_ok=True)
    cfg.build_dir.mkdir(parents=True, exist_ok=True)

    cibuildwheel = find_cibuildwheel(cfg)
    env = {**os.environ, **build_environment(cfg)}
    command = [*cibuildwheel, "--platform", cfg.platform]

    if args.list:
        return subprocess.run([*command, "--print-build-identifiers", str(cfg.src_dir)], env=env).returncode

    cfg.output_dir.mkdir(parents=True, exist_ok=True)
    print(f"Platform:  {cfg.platform}")
    print(f"Build:     {cfg.build}")
    print(f"Output:    {cfg.output_dir}")
    print(f"Cache dir: {cfg.cache_dir} (ccache: {cfg.use_ccache})")
    sys.stdout.flush()

    result = subprocess.run(
        [*command, "--output-dir", str(cfg.output_dir), *extra, str(cfg.src_dir)],
        cwd=cfg.src_dir,
        env=env,
    )
    print_ccache_stats(cfg)
    return result.returncode


if __name__ == "__main__":
    sys.exit(main())
