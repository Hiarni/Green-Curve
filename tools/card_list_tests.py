"""Tests for tools/card_list.py; run by `python tools/update_signing.py self-test`."""

import base64
import os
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
                      HEAD + b"arch 0x000001C0 rubin\n", HEAD + b"arch 0x000001B0 lovelace\n",
                      HEAD + b"arch 0x1C0 blackwell\n", HEAD + b"\n",
                      HEAD + b"arch 0x000001C0 blackwell\narch 0x000001C0 turing\n"):
            with self.assertRaises(ValueError, msg=repr(wrong)):
                card_list.parse(wrong)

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
