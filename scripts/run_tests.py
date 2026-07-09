#!/usr/bin/env python3
"""Compile and execute the native unit test suite."""
import os
import shutil
import subprocess
import sys
from pathlib import Path


def _find_compiler() -> str:
    """
    Locate host C compiler.

    Parameters
    ----------
    None

    Returns
    -------
    str
        Path or command name for host C compiler.
    """
    return shutil.which("clang") or shutil.which("gcc") or "cc"


def _find_pico_sdk() -> Path:
    """
    Locate Pico SDK directory.

    Parameters
    ----------
    None

    Returns
    -------
    pathlib.Path
        Path to Pico SDK installation.
    """
    env_path = os.environ.get("PICO_SDK_PATH")
    if env_path and Path(env_path).is_dir():
        return Path(env_path)
    default_sdk = Path.home() / ".pico-sdk/sdk/2.2.0"
    alt_sdk = Path.home() / ".pico-sdk/sdk/2.3.1"
    return default_sdk if default_sdk.is_dir() else alt_sdk


def _find_mbedtls(sdk_dir: Path) -> Path:
    """
    Locate mbedTLS inside Pico SDK.

    Parameters
    ----------
    sdk_dir : pathlib.Path
        Pico SDK base directory.

    Returns
    -------
    pathlib.Path
        Path to mbedtls library directory.
    """
    env_mbedtls = os.environ.get("PICO_MBEDTLS_PATH")
    if env_mbedtls and Path(env_mbedtls).is_dir():
        return Path(env_mbedtls)
    return sdk_dir / "lib/mbedtls"


def _find_argon2() -> Path:
    """
    Locate Argon2 reference sources.

    Parameters
    ----------
    None

    Returns
    -------
    pathlib.Path
        Path to Argon2 source directory.
    """
    return Path("build/_deps/argon2_ref-src")


def _mbedtls_sources(mbedtls_dir: Path) -> list[str]:
    """
    Return mbedTLS C source files.

    Parameters
    ----------
    mbedtls_dir : pathlib.Path
        mbedTLS base directory.

    Returns
    -------
    list[str]
        mbedTLS source file paths.
    """
    lib_dir = mbedtls_dir / "library"
    names = ("chachapoly.c", "chacha20.c", "poly1305.c", "constant_time.c")
    return [str(lib_dir / name) for name in names]


def _argon2_sources(argon2_dir: Path) -> list[str]:
    """
    Return Argon2 reference C source files.

    Parameters
    ----------
    argon2_dir : pathlib.Path
        Argon2 base directory.

    Returns
    -------
    list[str]
        Argon2 source file paths.
    """
    src_dir = argon2_dir / "src"
    names = ("argon2.c", "core.c", "ref.c", "encoding.c", "blake2/blake2b.c")
    return [str(src_dir / name) for name in names]


def _include_flags(mbedtls_dir: Path, argon2_dir: Path) -> list[str]:
    """
    Compose compiler include and macro flags.

    Parameters
    ----------
    mbedtls_dir : pathlib.Path
        mbedTLS directory path.
    argon2_dir : pathlib.Path
        Argon2 directory path.

    Returns
    -------
    list[str]
        Include flags for compilation.
    """
    return [
        "-Iinclude",
        "-Itest",
        "-Itest/mock",
        "-Itest/unity",
        f"-I{mbedtls_dir}/include",
        f"-I{mbedtls_dir}/library",
        f"-I{argon2_dir}/include",
        f"-I{argon2_dir}/src",
        '-DMBEDTLS_CONFIG_FILE="mbedtls_config.h"',
        "-DARGON2_NO_THREADS",
    ]


def _compile_test_binary(out_bin: Path) -> int:
    """
    Compile test binary with host C compiler.

    Parameters
    ----------
    out_bin : pathlib.Path
        Output executable destination path.

    Returns
    -------
    int
        Compiler return code.
    """
    mbedtls = _find_mbedtls(_find_pico_sdk())
    argon2 = _find_argon2()
    sources = [
        "test/unity/unity.c",
        "test/test_ouroboros_and_security.c",
    ] + _mbedtls_sources(mbedtls) + _argon2_sources(argon2)
    flags = ["-Wall", "-Wextra", "-O2", "-o", str(out_bin)]
    includes = _include_flags(mbedtls, argon2)
    cmd = [_find_compiler()] + flags + includes + sources
    return subprocess.run(cmd).returncode


def _execute_test(out_bin: Path) -> int:
    """
    Execute compiled test binary.

    Parameters
    ----------
    out_bin : pathlib.Path
        Test executable path.

    Returns
    -------
    int
        Test process exit code.
    """
    return subprocess.run([str(out_bin)]).returncode


def main() -> int:
    """
    Build and execute test suite.

    Parameters
    ----------
    None

    Returns
    -------
    int
        Process return code.
    """
    out_dir = Path("build/test")
    out_dir.mkdir(parents=True, exist_ok=True)
    out_bin = out_dir / "test_ouroboros_and_security"
    rc = _compile_test_binary(out_bin)
    return _execute_test(out_bin) if rc == 0 else rc


if __name__ == "__main__":
    sys.exit(main())
