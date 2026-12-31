# SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
# SPDX-License-Identifier: MIT
"""The public keys installed copies accept, read from source/update_verify_keys.h.

Published metadata counts as valid under any listed key, exactly as a client
sees it.  Signing uses ACTIVE unless another slot is named: older copies may not
know a NEXT key that was replaced since, so its use is a decision, not a guess.
"""
import os
import re
from pathlib import Path

SLOTS = ("active", "next")
_KEY_FILES = {"active": "update-signing-key.txt", "next": "update-signing-key-next.txt"}


def listed(root):
    """{slot name in lower case: 128 hex digits} for GC_UPDATE_PUBLIC_KEYS."""
    header = Path(root) / "source" / "update_verify_keys.h"
    text = header.read_text(encoding="utf-8")
    arrays = {name: bytes(int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{2})", body)).hex()
              for name, body in re.findall(
                  r"\bGC_UPDATE_PUBLIC_KEY_([A-Z0-9]+)\[[^\]]+\]\s*=\s*\{(.*?)\};", text, re.DOTALL)}
    accepted = re.search(r"\bGC_UPDATE_PUBLIC_KEYS\[\]\s*=\s*\{(.*?)\};", text, re.DOTALL)
    names = re.findall(r"\bGC_UPDATE_PUBLIC_KEY_([A-Z0-9]+)\b", accepted.group(1)) if accepted else []
    if "ACTIVE" not in names or any(len(arrays.get(name, "")) != 128 for name in names):
        raise ValueError(f"could not read the accepted update keys from {header}")
    return {name.lower(): arrays[name] for name in names}


def key_hex(root, slot):
    keys = listed(root)
    if slot not in keys:
        raise ValueError(f"no installed copy accepts a key in the slot '{slot}'")
    return keys[slot]


def default_key_path(slot="active"):
    home = os.environ.get("USERPROFILE") or os.environ.get("HOME")
    return Path(home) / ".greencurve-keys" / _KEY_FILES[slot] if home else None


def verify_arguments(root):
    """`--pubkey` arguments of update_signing.py verify for every accepted key."""
    return [part for key in listed(root).values() for part in ("--pubkey", key)]


def add_slot_argument(parser):
    parser.add_argument("--signing-slot", choices=SLOTS, default="active",
                        help="which embedded key signs (default: active); 'next' is for a key change")
