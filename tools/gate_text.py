# SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
# SPDX-License-Identifier: MIT
"""What the source gates read: tracked files in any encoding, and gate modules
without their own search patterns."""
import ast
import codecs
import functools
import os
import subprocess
import tempfile


@functools.lru_cache(maxsize=None)
def _without_gate_calls(text):
    def is_gate_call(node):
        if isinstance(node, (ast.For, ast.If)):
            return all(is_gate_call(child) for child in node.body + node.orelse)
        if not isinstance(node, ast.Expr) or not isinstance(node.value, ast.Call):
            return False
        function = node.value.func
        name = getattr(function, "id", None) or getattr(function, "attr", "")
        return name.startswith(("require_", "forbid_"))

    lines = text.split("\n")
    for node in ast.walk(ast.parse(text)):
        if is_gate_call(node):
            lines[node.lineno - 1:node.end_lineno] = [""] * (node.end_lineno - node.lineno + 1)
    return "\n".join(lines)


def searchable(path, text):
    """A rule about a Python file must not be met by the rule itself."""
    return _without_gate_calls(text) if path.endswith(".py") else text


def list_tracked(root):
    """Tracked paths exactly as they are named, or None without a git index."""
    try:
        result = subprocess.run(["git", "ls-files", "-z"], cwd=root, capture_output=True)
    except (OSError, ValueError):
        return None
    if result.returncode != 0:
        return None
    return [name for name in result.stdout.decode("utf-8", "replace").split("\0") if name]


def read_tracked(root, path):
    """The text of a tracked file, or None for a binary or absent one."""
    try:
        with open(os.path.join(root, path), "rb") as handle:
            data = handle.read()
    except OSError:
        return None
    if data.startswith((codecs.BOM_UTF16_LE, codecs.BOM_UTF16_BE)):
        return data.decode("utf-16", "replace")
    if b"\0" in data:
        return None
    try:
        return data.decode("utf-8-sig")
    except UnicodeDecodeError:
        return data.decode("latin-1")


def run_self_tests():
    rule = 'def check():\n    require_text(me, "needle",\n                 "label")\n'
    if "needle" in searchable("gate.py", rule) or "needle" not in searchable("gate.cpp", rule) or \
            "needle" not in searchable("gate.py", rule + 'FLAG = "needle"\n'):
        raise AssertionError("a gate can still be met by its own search pattern")
    with tempfile.TemporaryDirectory(prefix="greencurve-gate-text-") as root:
        names = {"\u00fcbersicht.md": "utf-8", "powershell.txt": "utf-16", "ansi.txt": "latin-1"}
        for name, encoding in names.items():
            with open(os.path.join(root, name), "w", encoding=encoding) as handle:
                handle.write("\u00fc needle")
        with open(os.path.join(root, "image.bin"), "wb") as handle:
            handle.write(b"\x89\0\xff")
        subprocess.run(["git", "init", "-q"], cwd=root, check=True, capture_output=True)
        subprocess.run(["git", "add", "-A"], cwd=root, check=True, capture_output=True)
        if sorted(list_tracked(root)) != sorted([*names, "image.bin"]):
            raise AssertionError("tracked names are not listed as they are")
        for name in names:
            if "\u00fc needle" not in (read_tracked(root, name) or ""):
                raise AssertionError(f"a tracked text file was skipped: {name!r}")
        if read_tracked(root, "image.bin") is not None:
            raise AssertionError("a binary file counts as text")
    print("gate_text self-tests passed")
