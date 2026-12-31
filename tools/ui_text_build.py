# SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
# SPDX-License-Identifier: MIT
"""Turn source/text/de_*.txt into the tables of source/ui_text_de.h and check them.

Every English line must still exist in the source, so a reworded message cannot
silently lose its translation.  A translation carries the same format codes in
the same order.

    python tools/ui_text_build.py          write the tables
    python tools/ui_text_build.py --check  fail when it is out of date
"""
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CODE = re.compile(r"(?<!%)%[-+#0-9.*]*[hlzjtIL]*[diuxXcsSfgeEGp]")
LITERAL = r'L?"(?:[^"\\\n]|\\.)*"'
RUN = re.compile(LITERAL + r"(?:\s*(?://[^\n]*\n\s*)*" + LITERAL + ")*")
NEWLINE = re.compile(r"(?:\\r)?\\n")


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8", errors="replace") as handle:
        return handle.read()


def source_lines():
    """Every line of every string the programs contain, adjacent parts joined."""
    lines = set()
    for path in glob.glob(os.path.join(ROOT, "source", "*.[ch]*")):
        name = os.path.basename(path)
        for run in RUN.finditer(read("source/" + name)):
            parts = re.findall(LITERAL, run.group())
            joined = "".join(p[2:-1] if p[0] == "L" else p[1:-1] for p in parts)
            lines.update(line for line in NEWLINE.split(joined) if line)
    return lines


def in_source(part, everything):
    """Whole, or as two pieces the program puts together while it runs."""
    if "\u00b0" in part:  # the degree sign is a macro in the source
        return all(in_source(piece, everything) for piece in part.split("\u00b0") if piece)
    return part in everything or any(
        part[:cut] in everything and part[cut:] in everything for cut in range(1, len(part)))


def entries():
    for path in sorted(glob.glob(os.path.join(ROOT, "source", "text", "de_*.txt"))):
        english = None
        for number, line in enumerate(read("source/text/" + os.path.basename(path)).splitlines(), 1):
            where = f"{os.path.basename(path)}:{number}"
            if line.startswith("= "):
                if english is None:
                    raise ValueError(f"{where}: a German line without an English one")
                yield where, english, line[2:]
                english = None
            elif line and not line.startswith("# "):
                if english is not None:
                    raise ValueError(f"{where}: no German text for {english!r}")
                english = line


def build():
    """Return ({path: table text}, list of problems)."""
    lines = source_lines()
    everything = "\n".join(lines)
    # The terminal interface has a table of its own, so it may word a text differently.
    tables, parts, problems = {}, {}, []
    for where, english, german in entries():
        part = where.split(".")[0]
        table = tables.setdefault(part == "de_linux", {})
        if english.endswith("~"):
            found = {line.strip() for line in lines if line.strip().startswith(english[:-1])}
            found = {CODE.sub(lambda m: m.group().replace("hs", "s"), line) for line in found}
            if len(found) != 1:
                problems.append(f"{where}: {len(found)} source texts start with {english!r}")
                continue
            english = found.pop()
        pairs = list(zip(NEWLINE.split(english), NEWLINE.split(german)))
        if len(NEWLINE.split(english)) != len(NEWLINE.split(german)):
            problems.append(f"{where}: number of lines differs")
        for en, de in pairs:
            fixed = [part for part in CODE.split(en) if re.search(r"[A-Za-z]{2}", part)]
            missing = [part for part in fixed if not in_source(part.strip(), everything)]
            if missing or not fixed:
                problems.append(f"{where}: not in the source: {missing or [en]}")
            if [c[-1] for c in CODE.findall(en)] != [c[-1] for c in CODE.findall(de)]:
                problems.append(f"{where}: format codes differ: {en!r}")
            if en not in table:
                parts.setdefault(part, []).append((en, de))
            if table.setdefault(en, de) != de:
                problems.append(f"{where}: two translations for {en!r}")
    files = {}
    for part, pairs in parts.items():
        files[f"source/text/{part}.inc"] = (
            f"// Written by tools/ui_text_build.py from source/text/{part}.txt.  Do not edit.\n" +
            "".join(f'{{ "{en}", "{de}" }},\n' for en, de in pairs))
        header = "source/linux_tui_text.h" if part == "de_linux" else "source/ui_text_de.h"
        if f'#include "text/{part}.inc"' not in read(header):
            problems.append(f"{header} does not include text/{part}.inc")
    return files, problems


DIALOG_TEXT = re.compile(r"gui_profile_dialog_(?:create|label|button|combo_add|set_text)\([^;]*;")


def untranslated_dialog_texts():
    """Words of the profile windows without a German line."""
    known = "\n".join(english for _, english, _ in entries())
    problems = []
    for path in glob.glob(os.path.join(ROOT, "source", "gui_profile_*.cpp")):
        name = os.path.basename(path)
        for call in DIALOG_TEXT.finditer(read("source/" + name)):
            for literal in re.findall(r'"((?:[^"\\\n]|\\.)*)"', call.group()):
                if (re.search(r"[A-Za-z]{3}", literal) and literal.strip() not in known and
                        not re.fullmatch(r"GreenCurve\w+", literal)):  # window class
                    problems.append(f"{name}: no German text for {literal!r}")
    return problems


def check():
    files, problems = build()
    problems += untranslated_dialog_texts()
    for path, text in files.items():
        if not os.path.exists(os.path.join(ROOT, path)) or read(path) != text:
            problems.append(f"{path} is out of date: run python tools/ui_text_build.py")
    return problems


def main(argv):
    if "--check" in argv:
        problems = check()
    else:
        files, problems = build()
        for path, text in ({} if problems else files).items():
            with open(os.path.join(ROOT, path), "w", encoding="utf-8", newline="\n") as handle:
                handle.write(text)
    for problem in problems:
        print(problem)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
