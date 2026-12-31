"""The signed card list: check it, or check and sign it.

    python tools/card_list.py check
    python tools/card_list.py sign --key <private key file> --out <folder>

The list is cards/greencurve-cards.txt.  A new card gets one line, e.g.
"arch 0x000001C0 blackwell", and the serial goes up by one.  The rules are the
ones the program applies (source/gpu_card_list_policy.h).  Nothing is uploaded.
"""

import argparse
import base64
import os
import re
import subprocess
import sys

import update_signing

ASSET = "greencurve-cards.txt"
SIGNATURE_ASSET = "greencurve-cards.sig"
HEADER = "greencurve-card-list 1"
LAYOUTS = ("pascal", "turing", "ampere", "lovelace", "blackwell")
BUILT_IN = {0x130: "pascal", 0x160: "turing", 0x170: "ampere", 0x190: "lovelace", 0x1B0: "blackwell"}
MAX_BYTES, MAX_ENTRIES = 2048, 32
DEFAULT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "cards", ASSET)


def parse(payload):
    """Return (serial, {architecture: layout}) or raise ValueError."""
    if not payload or len(payload) > MAX_BYTES or not payload.endswith(b"\n"):
        raise ValueError("the list is empty, too long or has no end of line")
    lines = payload.decode("ascii")[:-1].split("\n")
    if lines[0] != HEADER:
        raise ValueError(f"the first line must be '{HEADER}'")
    serial = re.fullmatch(r"serial ([1-9]\d{0,8})", lines[1]) if len(lines) > 1 else None
    if not serial:
        raise ValueError("the second line must be 'serial <number>'")
    cards = {}
    for line in lines[2:]:
        match = re.fullmatch(r"arch 0x([0-9A-F]{8}) ([a-z]+)", line)
        if not match:
            raise ValueError(f"not a card line: {line!r}")
        architecture = int(match[1], 16)
        if match[2] not in LAYOUTS:
            raise ValueError(f"unknown layout: {match[2]}")
        if not architecture or architecture in cards:
            raise ValueError(f"architecture {match[1]} is listed twice or 0")
        # Older versions still need a card that newer ones have built in.
        if BUILT_IN.get(architecture, match[2]) != match[2]:
            raise ValueError(f"architecture {match[1]} is built in as {BUILT_IN[architecture]}")
        cards[architecture] = match[2]
    if len(cards) > MAX_ENTRIES:
        raise ValueError("too many cards")
    return int(serial[1]), cards


def require_follows(before, now):
    """A changed list needs a higher serial, or no installed copy takes it."""
    if before and before != now and parse(now)[0] <= parse(before)[0]:
        raise ValueError(f"the list changed, its serial must be higher than {parse(before)[0]}")


def at_commit(root, commit):
    """The list as committed there, b"" when that commit has none."""
    if subprocess.run(["git", "cat-file", "-e", f"{commit}^{{commit}}"], cwd=root, capture_output=True).returncode:
        raise ValueError(f"unknown commit {commit}")
    result = subprocess.run(["git", "show", f"{commit}:cards/{ASSET}"], cwd=root, capture_output=True)
    return b"" if result.returncode else result.stdout.replace(b"\r\n", b"\n")


def require_reviewed(root, commit, version):
    """The list to sign is the committed one, and follows the release before."""
    now = at_commit(root, commit)
    with open(os.path.join(root, "cards", ASSET), "rb") as handle:
        if handle.read().replace(b"\r\n", b"\n") != now:
            raise ValueError("the card list differs from the reviewed commit")
    tags = subprocess.run(["git", "tag", "--merged", commit, "--sort=-creatordate"], cwd=root,
                          capture_output=True, text=True, check=True).stdout.split()
    before = [tag for tag in tags if tag != version]
    require_follows(at_commit(root, before[0]) if before else b"", now)


def sign(path, key_path, directory):
    with open(path, "rb") as handle:
        payload = handle.read().replace(b"\r\n", b"\n")
    parse(payload)
    key = update_signing.read_private_key(key_path)
    signature = update_signing.sign(key, payload)
    if not update_signing.verify(update_signing.public_key_from_private(key), payload, signature):
        raise SystemExit("internal error: fresh signature failed to verify")
    out = (os.path.join(directory, ASSET), os.path.join(directory, SIGNATURE_ASSET))
    for name, content in zip(out, (payload, base64.b64encode(signature) + b"\n")):
        with open(name, "wb") as handle:
            handle.write(content)
    return out


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=("check", "sign"))
    parser.add_argument("--list", default=DEFAULT)
    parser.add_argument("--key")
    parser.add_argument("--out", default=".")
    args = parser.parse_args(argv)
    with open(args.list, "rb") as handle:
        serial, cards = parse(handle.read().replace(b"\r\n", b"\n"))
    print(f"serial {serial}, {len(cards)} card(s)")
    if args.command == "sign":
        if not args.key:
            parser.error("sign needs --key")
        print("wrote " + " and ".join(sign(args.list, args.key, args.out)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
