# SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
# SPDX-License-Identifier: MIT
"""Which build.py switches go together, and one run per checkout at a time."""
import argparse
import contextlib
import io
import os
import subprocess
import sys
import tempfile

import zig_cache

# Each of these ends the run, so whatever else was asked for would be dropped.
FINAL_MODES = ("gates", "lsp", "tidy", "tidy_baseline")
STACKED_MODES = ("test", "fuzz", "check")


def problem(args):
    """The reason this combination cannot be honoured, or None."""
    final = [name for name in FINAL_MODES if getattr(args, name)]
    stacked = [name for name in STACKED_MODES if getattr(args, name)]
    if final and len(final) + len(stacked) > 1:
        return "run these separately: " + ", ".join(
            "--" + name.replace("_", "-") for name in final + stacked)
    if args.asan and not args.test:
        return "--asan only applies to --test"
    if args.sanitizer and not stacked:
        return "--sanitizer is for --test or --check, not for a release build"
    return None


def builds_windows_binaries(args):
    """--test and --fuzz build with the pinned toolchain only; --check after them
    covers the same Windows variants as it does alone."""
    return not (args.lsp or args.tidy or args.tidy_baseline or args.sanitizer
                or ((args.test or args.fuzz) and not args.check))


class _RunLock(zig_cache.ZigLinkLock):
    _LOCKFILE_NAME = "build-run.lock"


_held = None


def lock_checkout(work_dir):
    """Two runs would delete each other's scratch folders and mix up symbols.
    The operating system drops the lock when this process ends."""
    global _held
    lock = _RunLock(work_dir)
    if not lock.acquire(blocking=False):
        sys.exit("ERROR: another build.py run is using this checkout; wait for it to finish")
    _held = lock


def run_self_tests(run_compiler):
    def verdict(*switches):
        names = FINAL_MODES + STACKED_MODES + ("asan", "sanitizer")
        return problem(argparse.Namespace(**{name: name in switches for name in names}))

    for allowed in ((), ("test",), ("test", "check"), ("test", "fuzz", "check"), ("gates",),
                    ("tidy",), ("test", "asan"), ("check", "sanitizer"), ("test", "sanitizer")):
        if verdict(*allowed):
            raise AssertionError(f"build modes refused: {allowed}")
    for refused in (("test", "tidy"), ("test", "gates"), ("test", "lsp"), ("gates", "lsp"),
                    ("asan",), ("check", "asan"), ("sanitizer",)):
        if not verdict(*refused):
            raise AssertionError(f"build modes silently drop a request: {refused}")
    for switches, expected in (((), True), (("check",), True), (("test", "check"), True),
                               (("fuzz", "check"), True), (("test",), False), (("tidy",), False)):
        names = FINAL_MODES + STACKED_MODES + ("sanitizer",)
        args = argparse.Namespace(**{name: name in switches for name in names})
        if builds_windows_binaries(args) != expected:
            raise AssertionError(f"wrong Windows variants for {switches}")
    with tempfile.TemporaryDirectory(prefix="greencurve-run-lock-") as work:
        lock = _RunLock(work)
        if not lock.acquire(blocking=False):
            raise AssertionError("the run lock was not free")
        code = "import sys; sys.path.insert(0, sys.argv[1]); import build_modes; " \
               "build_modes.lock_checkout(sys.argv[2])"
        command = [sys.executable, "-c", code, os.path.dirname(os.path.abspath(__file__)), work]
        try:
            second = subprocess.run(command, capture_output=True, timeout=60)
        finally:
            lock.release()
        if second.returncode == 0 or b"another build.py run" not in second.stderr:
            raise AssertionError("a second run was not refused")
        if subprocess.run(command, capture_output=True, timeout=60).returncode != 0:
            raise AssertionError("the run lock outlived its owner")
    # A diagnostic that quotes a character outside the code page stays readable.
    printed = io.StringIO()
    code = "import sys; sys.stderr.buffer.write(bytes.fromhex('e2978f') + b' error: x'); sys.exit(1)"
    with contextlib.redirect_stdout(printed):
        result = run_compiler([sys.executable, "-c", code])
    if result != 1 or "\u25cf error: x" not in printed.getvalue():
        raise AssertionError("compiler output was lost")
    print("build_modes self-tests passed")
