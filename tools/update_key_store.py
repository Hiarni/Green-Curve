#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
# SPDX-License-Identifier: MIT
"""Keep the offline update signing key encrypted, with a password backup.

    python tools/update_key_store.py protect <key file> --backup <backup file>
    python tools/update_key_store.py restore <backup file> <key file>
    python tools/update_key_store.py check   <backup file> <key file>

`protect` writes the backup first, reads it back with the password, and only
then replaces the plain key by one that Windows encrypts for this user (DPAPI).
Such a file is useless on another PC or account, so the backup is not optional.
The password is asked for, never passed as an argument.

The backup is standard library only, like the signer: scrypt turns password and
a random salt into 64 bytes, the first half masks the 32-byte key and the second
half authenticates the file.  The mask is as long as the key and used once.
"""

import argparse
import base64
import binascii
import ctypes
import getpass
import hashlib
import hmac
import os
import re
import secrets
import sys
import tempfile

DPAPI_PREFIX = "dpapi:"
_ENTROPY = b"Green Curve update signing key v1"
_UI_FORBIDDEN = 1
_BACKUP_HEADER = "# Green Curve update signing key -- password-protected backup.\n"
_BACKUP = re.compile(r"scrypt-v1:([0-9a-f]{32}):([0-9a-f]{64}):([0-9a-f]{64})")
_SCRYPT = {"n": 2 ** 17, "r": 8, "p": 1, "maxmem": 256 * 1024 * 1024}
MIN_PASSWORD = 12


class _Blob(ctypes.Structure):
    _fields_ = [("size", ctypes.c_uint32), ("data", ctypes.c_void_p)]


def _dpapi(function, data):
    if os.name != "nt":
        raise OSError("this key file can only be used on the Windows PC that encrypted it")
    crypt32 = ctypes.WinDLL("crypt32", use_last_error=True)
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel32.LocalFree.argtypes = [ctypes.c_void_p]
    call = getattr(crypt32, function)
    call.argtypes = [ctypes.POINTER(_Blob), ctypes.c_void_p, ctypes.POINTER(_Blob),
                     ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(_Blob)]
    call.restype = ctypes.c_int
    buffers = [ctypes.create_string_buffer(part, len(part)) for part in (data, _ENTROPY)]
    source, entropy = (_Blob(len(b), ctypes.cast(b, ctypes.c_void_p)) for b in buffers)
    result = _Blob()
    if not call(ctypes.byref(source), None, ctypes.byref(entropy), None, None,
                _UI_FORBIDDEN, ctypes.byref(result)):
        raise OSError(f"{function} failed (error {ctypes.get_last_error()}); the key belongs to "
                      "another Windows account or PC -- restore it from the backup")
    try:
        return ctypes.string_at(result.data, result.size)
    finally:
        kernel32.LocalFree(result.data)


def encrypt_line(private_key):
    sealed = _dpapi("CryptProtectData", private_key.to_bytes(32, "big"))
    return DPAPI_PREFIX + base64.b64encode(sealed).decode("ascii")


def decrypt_line(line):
    """The key as 64 hex digits, the form a plain key file holds."""
    try:
        sealed = base64.b64decode(line[len(DPAPI_PREFIX):], validate=True)
    except (binascii.Error, ValueError):
        raise ValueError("malformed encrypted key") from None
    return _dpapi("CryptUnprotectData", sealed).hex()


def _derive(password, salt):
    return hashlib.scrypt(password.encode("utf-8"), salt=salt, dklen=64, **_SCRYPT)


def _seal(stream, salt, private_key):
    masked = bytes(a ^ b for a, b in zip(private_key.to_bytes(32, "big"), stream[:32]))
    return masked, hmac.new(stream[32:], salt + masked, hashlib.sha256).digest()


def make_backup(private_key, password):
    if len(password) < MIN_PASSWORD:
        raise ValueError(f"the password needs at least {MIN_PASSWORD} characters")
    salt = secrets.token_bytes(16)
    masked, tag = _seal(_derive(password, salt), salt, private_key)
    return f"{_BACKUP_HEADER}scrypt-v1:{salt.hex()}:{masked.hex()}:{tag.hex()}\n"


def open_backup(text, password):
    match = _BACKUP.search(text)
    if not match:
        raise ValueError("this is not a backup of the update signing key")
    salt, masked, tag = (bytes.fromhex(part) for part in match.groups())
    stream = _derive(password, salt)
    if not hmac.compare_digest(hmac.new(stream[32:], salt + masked, hashlib.sha256).digest(), tag):
        raise ValueError("wrong password, or the backup is damaged")
    return int.from_bytes(bytes(a ^ b for a, b in zip(masked, stream[:32])), "big")


def _read(path):
    with open(path, "r", encoding="utf-8") as handle:
        return handle.read()


def protect(path, backup_path, ask=getpass.getpass):
    import update_signing  # imports this module
    private_key = update_signing.read_private_key(path)
    if not os.path.exists(backup_path):
        password = ask("Password for the backup: ")
        if ask("Once more: ") != password:
            raise ValueError("the passwords differ")
        text = make_backup(private_key, password)
        with open(backup_path, "x", encoding="utf-8", newline="\n") as handle:
            handle.write(text)
            handle.flush()
            os.fsync(handle.fileno())
    if open_backup(_read(backup_path), ask("Password again, to test the backup: ")) != private_key:
        raise ValueError("the backup holds a different key; nothing was changed")
    if DPAPI_PREFIX in _read(path):
        return "The backup fits; the key was already encrypted."
    pending = str(path) + ".new"
    try:
        update_signing.write_private_key(pending, private_key, encrypt_line(private_key))
        if update_signing.read_private_key(pending) != private_key:
            raise ValueError("the encrypted key does not read back; nothing was changed")
        os.replace(pending, path)
    finally:
        if os.path.exists(pending):
            os.remove(pending)
    return "The backup fits and the key is now encrypted for this Windows user."


def restore(backup_path, path, ask=getpass.getpass):
    import update_signing  # imports this module
    private_key = open_backup(_read(backup_path), ask("Password of the backup: "))
    line = encrypt_line(private_key) if os.name == "nt" else None
    update_signing.write_private_key(path, private_key, line)
    return "Restored."


def check(backup_path, path, ask=getpass.getpass):
    import update_signing  # imports this module
    if open_backup(_read(backup_path), ask("Password of the backup: ")) != \
            update_signing.read_private_key(path):
        raise ValueError("the backup holds a different key")
    return "The backup fits this key."


def run_self_tests():
    import update_signing  # imports this module
    key, other = 0x1234567890ABCDEF << 128, 0x77
    good, wrong = "a long pass phrase", "another pass phrase"
    text = make_backup(key, good)
    assert open_backup(text, good) == key and f"{key:064x}" not in text
    damaged = text.replace(":", ":0", 1)
    for candidate, password in ((text, wrong), (damaged, good), ("", good)):
        try:
            open_backup(candidate, password)
        except ValueError:
            continue
        raise AssertionError("an unusable backup was accepted")
    try:
        make_backup(key, "short")
        raise AssertionError("a short password was accepted")
    except ValueError:
        pass
    with tempfile.TemporaryDirectory(prefix="greencurve-key-store-") as work:
        path, backup, again = (os.path.join(work, name) for name in ("key", "backup", "again"))
        update_signing.write_private_key(path, key)
        plain = _read(path)
        # A backup of another key must not cost the only copy of this one.
        with open(backup, "w", encoding="utf-8") as handle:
            handle.write(make_backup(other, good))
        for passwords in ([wrong], [good]):
            try:
                protect(path, backup, lambda _prompt, left=passwords: left[0])
            except ValueError:
                assert _read(path) == plain
                continue
            raise AssertionError("a foreign backup allowed the key to be replaced")
        os.remove(backup)
        if os.name == "nt":
            protect(path, backup, lambda _prompt: good)
            assert f"{key:064x}" not in _read(path) and DPAPI_PREFIX in _read(path)
            assert update_signing.read_private_key(path) == key
            assert not os.path.exists(path + ".new")
        else:
            with open(backup, "w", encoding="utf-8") as handle:
                handle.write(make_backup(key, good))
        restore(backup, again, lambda _prompt: good)
        assert update_signing.read_private_key(again) == key
        check(backup, again, lambda _prompt: good)
    print("update_key_store self-tests passed")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    one = commands.add_parser("protect", help="back the key up, then encrypt it for this user")
    one.add_argument("key")
    one.add_argument("--backup", required=True)
    for name in ("restore", "check"):
        two = commands.add_parser(name)
        two.add_argument("backup")
        two.add_argument("key")
    commands.add_parser("self-test")
    args = parser.parse_args(argv)
    try:
        if args.command == "self-test":
            run_self_tests()
        elif args.command == "protect":
            print(protect(args.key, args.backup))
        elif args.command == "restore":
            print(restore(args.backup, args.key))
        else:
            print(check(args.backup, args.key))
    except (OSError, ValueError) as error:
        sys.exit(f"error: {error}")


if __name__ == "__main__":
    main()
