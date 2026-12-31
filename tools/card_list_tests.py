"""Tests for tools/card_list.py; run by `python tools/update_signing.py self-test`."""

import base64
import os
import subprocess
import tempfile
import unittest

import card_list
import update_signing

HEAD = b"greencurve-card-list 1\nserial 7\n"


class CardListTests(unittest.TestCase):
    def test_reads_the_list_in_the_repository(self):
        with open(card_list.DEFAULT, "rb") as handle:
            serial, _ = card_list.parse(handle.read().replace(b"\r\n", b"\n"))
        self.assertGreater(serial, 0)

    def test_takes_known_layouts_only(self):
        self.assertEqual(card_list.parse(HEAD + b"arch 0x000001C0 blackwell\n"), (7, {0x1C0: "blackwell"}))
        for wrong in (b"", b"greencurve-card-list 1\n", HEAD[:-1], b"greencurve-card-list 1\nserial 0\n",
                      HEAD + b"arch 0x000001C0 rubin\n", HEAD + b"arch 0x000001B0 lovelace\n", HEAD + b"arch 0x00000000 turing\n",
                      HEAD + b"arch 0x1C0 blackwell\n", HEAD + b"\n",
                      HEAD + b"arch 0x000001C0 blackwell\narch 0x000001C0 turing\n"):
            with self.assertRaises(ValueError, msg=repr(wrong)):
                card_list.parse(wrong)

    def test_a_card_built_in_since_stays_listed(self):
        self.assertEqual(card_list.parse(HEAD + b"arch 0x000001B0 blackwell\n"), (7, {0x1B0: "blackwell"}))

    def test_a_changed_list_needs_a_higher_serial(self):
        changed = HEAD + b"arch 0x000001C0 blackwell\n"
        with self.assertRaises(ValueError):
            card_list.require_follows(HEAD, changed)
        card_list.require_follows(HEAD, changed.replace(b"serial 7", b"serial 8"))
        card_list.require_follows(HEAD, HEAD)
        card_list.require_follows(b"", changed)

    def test_only_the_reviewed_list_is_signed(self):
        with tempfile.TemporaryDirectory() as root:
            def git(*arguments):
                return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@example.invalid", "-c", "core.hooksPath=/dev/null",
                                       "-c", "commit.gpgsign=false", *arguments], cwd=root, check=True, capture_output=True, text=True).stdout.strip()

            def write(payload):
                with open(os.path.join(root, "cards", card_list.ASSET), "wb") as handle:
                    handle.write(payload)
            os.mkdir(os.path.join(root, "cards"))
            git("init", "-q")
            write(HEAD)
            git("add", "."), git("commit", "-qm", "one"), git("tag", "1.0.0")
            first = git("rev-parse", "HEAD")
            card_list.require_reviewed(root, first, "1.0.0")
            write(HEAD + b"arch 0x000001C0 blackwell\n")
            with self.assertRaisesRegex(ValueError, "differs from the reviewed commit"):
                card_list.require_reviewed(root, first, "1.0.0")
            git("commit", "-qam", "two")
            with self.assertRaisesRegex(ValueError, "serial must be higher"):
                card_list.require_reviewed(root, git("rev-parse", "HEAD"), "1.1.0")

    def test_signs_exactly_the_bytes_it_writes(self):
        with tempfile.TemporaryDirectory() as folder:
            key = update_signing.generate_private_key()
            key_path, source = os.path.join(folder, "key"), os.path.join(folder, "list")
            update_signing.write_private_key(key_path, key)
            with open(source, "wb") as handle:
                handle.write(HEAD.replace(b"\n", b"\r\n"))
            text_path, signature_path = card_list.sign(source, key_path, folder)
            with open(text_path, "rb") as handle:
                payload = handle.read()
            with open(signature_path, "rb") as handle:
                signature = base64.b64decode(handle.read())
            self.assertEqual(payload, HEAD)
            public = update_signing.public_key_from_private(key)
            self.assertTrue(update_signing.verify(public, payload, signature))
            self.assertFalse(update_signing.verify(public, payload + b"x", signature))


def run_tests():
    result = unittest.TextTestRunner(verbosity=0).run(unittest.defaultTestLoader.loadTestsFromTestCase(CardListTests))
    if not result.wasSuccessful():
        raise SystemExit("card list tests failed")
