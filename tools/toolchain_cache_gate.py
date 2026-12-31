# SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
# SPDX-License-Identifier: MIT
"""CI may cache toolchain archives, never unpacked toolchains.

An archive is covered completely by its pinned SHA-256.  An unpacked tree is
only checked binary by binary, so a cached one could carry a changed header or
library into a build unnoticed.
"""

import re
import sys

UNPACKED_TREES = ("zig", "zig-linux", "llvm-mingw", "llvm-mingw-linux", "seven-zip")


def cached_paths(workflow_text):
    """Every entry of a `path: |` block belonging to an actions/cache step."""
    paths = []
    for step in re.split(r"(?m)^ {6}- ", workflow_text):
        if "actions/cache" not in step:
            continue
        block = re.search(r"(?m)^( *)path: \|\n((?:\1 +\S.*\n)+)", step)
        if block:
            paths.extend(line.strip() for line in block.group(2).splitlines())
        single = re.search(r"(?m)^ *path: (?!\|)(\S.*)$", step)
        if single:
            paths.append(single.group(1).strip())
    return paths


def unpacked_entries(workflow_text):
    return [path for path in cached_paths(workflow_text)
            if path.strip("./").split("/")[0] in UNPACKED_TREES]


def check(workflow_path):
    with open(workflow_path, encoding="utf-8") as handle:
        text = handle.read()
    found = unpacked_entries(text)
    if found or not cached_paths(text):
        print("Regression source check FAILED: CI toolchain cache")
        print(f"  unpacked toolchains in the cache: {', '.join(found) or 'no cache paths found'}")
        sys.exit(1)
    sample = "      - uses: actions/cache@x\n        with:\n          path: |\n            compilers/a.zip\n            zig\n"
    if unpacked_entries(sample) != ["zig"]:
        print("Regression source check FAILED: CI toolchain cache gate self-test")
        sys.exit(1)
