# SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
# SPDX-License-Identifier: MIT
"""Runs the shipped install scripts against stub commands and a temporary root,
plus the small Linux helper tools.  Run through linux_packages_tests."""
from contextlib import redirect_stdout
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch
import io
import json
import os
import shutil
import struct
import subprocess
import tempfile
import unittest

import compare_vf_curves
import deb_package
import driver_inspect
import linux_payload

ROOT = Path(__file__).resolve().parent.parent
FOREIGN_UNIT = "etc/systemd/system/greencurve.service"


def _bash():
    git = Path(os.environ.get("ProgramFiles", "")) / "Git" / "usr" / "bin" / "bash.exe"
    if os.name == "nt":
        return str(git) if git.is_file() else None
    return shutil.which("bash")


def _shell_path(path):
    text = str(path).replace("\\", "/")
    return "/" + text[0].lower() + text[2:] if text[1:3] == ":/" else text


class InstallScriptTests(unittest.TestCase):
    STUBS = {
        "id": 'case "$1" in -u) case "${2:-}" in "") echo 0;; alice|bob) echo 1000;; *) exit 1;; esac;; '
              '*) echo users;; esac',
        "getent": '[ "$1" = group ] && [ -f "$STATE/group" ]',
        "groupadd": 'echo groupadd >> "$STATE/log"; : > "$STATE/group"',
        "usermod": 'echo "usermod $*" >> "$STATE/log"',
        "systemctl": 'echo "systemctl $*" >> "$STATE/log"; [ "$1" = is-active ] && exit "${ACTIVE:-3}"; '
                     '[ "$1" = try-restart ] && exit "${RESTART:-0}"; exit 0',
        "systemd-sysusers": "exit 0",
        "logname": "exit 1",
        "loginctl": "exit 1",
        "runuser": "exit 0",
        "greencurve-stub": 'echo "binary $*" >> "$STATE/log"; exit "${BINARY_EXIT:-0}"',
    }

    def setUp(self):
        self.bash = _bash()
        if not self.bash:
            self.skipTest("no bash on this host; native Linux CI runs this")
        self.temp = Path(tempfile.mkdtemp(prefix="gc-install-script-"))
        self.addCleanup(shutil.rmtree, self.temp, True)
        self.state, self.stubs, self.root = (self.temp / name for name in ("state", "stubs", "root"))
        for directory in (self.state, self.stubs, self.root):
            directory.mkdir()
        for name, body in self.STUBS.items():
            (self.stubs / name).write_text(f"#!/bin/sh\n{body}\n", encoding="utf-8", newline="\n")
            (self.stubs / name).chmod(0o755)

    def _run(self, script, arguments=(), **variables):
        # Every absolute path the scripts own is moved below the temporary root.
        for prefix in ("/etc/systemd/", "/usr/lib/systemd/", "/var/lib/greencurve", "/usr/local/", "/run/"):
            script = script.replace(prefix, _shell_path(self.root) + prefix)
        env = {key: value for key, value in os.environ.items()
               if key not in ("SUDO_USER", "GREENCURVE_USER", "BASH_ENV")}
        env.update(STATE=_shell_path(self.state), STUBS=_shell_path(self.stubs), **variables)
        path = self.temp / "script.sh"
        path.write_text('PATH="$STUBS:$PATH"\n' + script, encoding="utf-8", newline="\n")
        result = subprocess.run([self.bash, "--noprofile", "--norc", _shell_path(path), *arguments],
                                env=env, capture_output=True, timeout=60)
        log = self.state / "log"
        calls = log.read_text(encoding="utf-8").splitlines() if log.exists() else []
        log.unlink(missing_ok=True)
        return result.returncode, (result.stdout + result.stderr).decode(errors="replace"), calls

    def _package(self, call, **variables):
        functions = linux_payload.read_install_scriptlet(str(ROOT)).decode("utf-8")
        return self._run(functions + "\n" + call + "\n", **variables)

    def _setup(self, *arguments, **variables):
        script = (ROOT / "tools" / "greencurve-setup.sh").read_text(encoding="utf-8")
        return self._run(script, arguments,
                         GREENCURVE_BINARY=_shell_path(self.stubs / "greencurve-stub"), **variables)

    def _create(self, relative):
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        text = "x"
        if relative == FOREIGN_UNIT:
            text = f"[Service]\nExecStart={_shell_path(self.root)}/usr/local/libexec/greencurve/greencurve --daemon\n"
        path.write_text(text, encoding="utf-8", newline="\n")
        return path

    def test_an_edited_or_masked_unit_is_still_the_packages(self):
        unit = self._create(FOREIGN_UNIT)
        for text in ("[Service]\nExecStart=/usr/bin/greencurve --daemon\n", ""):
            unit.write_text(text, encoding="utf-8", newline="\n")
            self.assertIn("systemctl try-restart greencurve.service", self._package("post_upgrade", ACTIVE="0")[2])
            self.assertIn("systemctl stop greencurve.service", self._package("pre_remove")[2])

    def test_package_leaves_the_setup_scripts_installation_alone(self):
        self._create(FOREIGN_UNIT)
        for step in ("post_install", "post_upgrade", "pre_remove"):
            with self.subTest(step=step):
                code, output, calls = self._package(step, ACTIVE="0", SUDO_USER="bob")
                self.assertEqual(code, 0, output)
                self.assertFalse([c for c in calls if c.startswith("systemctl")], calls)
                self.assertNotIn("restarted", output)
                if step != "pre_remove":
                    self.assertIn("greencurve-setup.sh uninstall", output)
                    # Its uninstall disables the resume unit as well.
                    self.assertIn("systemctl enable greencurve-resume.service", output)

    def test_upgrade_reports_a_daemon_that_did_not_come_back(self):
        code, output, _ = self._package("post_upgrade", ACTIVE="0", RESTART="1")
        self.assertEqual(code, 0, output)
        self.assertNotIn("restarted", output)
        self.assertIn("did not start again", output)
        # A used-up start limit would refuse the start the text recommends.
        self.assertIn("systemctl reset-failed greencurve.service", self._package("post_upgrade")[2])

    def test_removal_names_what_stays(self):
        self.assertIn("until a restart", self._package("pre_remove", ACTIVE="0")[1])
        self.assertNotIn("until a restart", self._package("pre_remove")[1])
        self.assertEqual(self._package("post_remove")[1], "")
        self._create("var/lib/greencurve/state")
        self.assertIn("rm -r", self._package("post_remove")[1])
        self._create(FOREIGN_UNIT)
        self.assertEqual(self._package("post_remove")[1], "")

    def test_uninstall_beside_a_package_leaves_its_daemon(self):
        self._create("usr/lib/systemd/system/greencurve.service")
        (self.root / "run/systemd/system").mkdir(parents=True)
        program = self._create("usr/local/libexec/greencurve/greencurve")
        state = self._create("var/lib/greencurve/state")
        code, output, calls = self._setup("uninstall", "--purge", BINARY_EXIT="1", ACTIVE="0")
        self.assertEqual(code, 0, output)
        self.assertTrue(state.exists())
        self.assertFalse([c for c in calls if c.startswith("binary")], calls)
        self.assertFalse(program.exists())
        unit = self._create(FOREIGN_UNIT)
        own = unit.read_text(encoding="utf-8")
        for text in ("[Service]\nExecStart=/usr/bin/greencurve --daemon\n", ""):
            unit.write_text(text, encoding="utf-8", newline="\n")
            code, output, calls = self._setup("uninstall")
            self.assertEqual(code, 0, output)
            self.assertFalse([c for c in calls if c.startswith("binary")], calls)
            self.assertTrue(unit.exists(), output)
        unit.write_text(own, encoding="utf-8", newline="\n")
        code, output, calls = self._setup("uninstall", "--purge")
        self.assertIn("binary --service-remove", calls)
        self.assertTrue(state.exists(), output)

    def test_package_alone_restarts_and_stops_its_own_service(self):
        _, output, calls = self._package("post_upgrade", ACTIVE="0")
        self.assertIn("restarted", output)
        self.assertIn("systemctl try-restart greencurve.service", calls)
        self.assertIn("systemctl stop greencurve.service", self._package("pre_remove")[2])

    def test_reinstall_after_a_removal_enrolls_again(self):
        _, output, calls = self._package("post_upgrade", SUDO_USER="bob")
        self.assertIn("groupadd", calls)
        self.assertIn("usermod -aG greencurve bob", calls)
        self.assertIn("greencurve-resume.service", output)
        # A plain upgrade adds nobody.
        self.assertFalse([c for c in self._package("post_upgrade", SUDO_USER="bob")[2] if "usermod" in c])

    def test_the_named_account_is_enrolled_and_nobody_in_its_place(self):
        _, _, calls = self._package("post_install", SUDO_USER="bob", GREENCURVE_USER="alice")
        self.assertIn("usermod -aG greencurve alice", calls)
        _, output, calls = self._package("post_install", SUDO_USER="bob", GREENCURVE_USER="alcie")
        self.assertFalse([c for c in calls if "usermod" in c])
        self.assertIn("usermod -aG greencurve", output)
        code, output, calls = self._setup("install", SUDO_USER="bob", GREENCURVE_USER="alcie")
        self.assertNotEqual(code, 0)
        self.assertIn("alcie", output)
        self.assertEqual(calls, [])

    def test_uninstall_deletes_nothing_under_a_running_daemon(self):
        (self.root / "run/systemd/system").mkdir(parents=True)
        for active in ("0", "1"):
            state = self._create("var/lib/greencurve/state")
            program = self._create("usr/local/libexec/greencurve/greencurve")
            code, output, _ = self._setup("uninstall", "--purge", BINARY_EXIT="1", ACTIVE=active)
            self.assertNotEqual(code, 0)
            self.assertIn("nothing was deleted", output)
            self.assertTrue(state.exists() and program.exists())
        # Not running: cleaned up, but the failure is still reported.
        code, output, _ = self._setup("uninstall", "--purge", BINARY_EXIT="1", ACTIVE="3")
        self.assertNotEqual(code, 0)
        self.assertFalse(state.exists() or program.exists(), output)
        self.assertNotIn("Done.", output)
        self._create("var/lib/greencurve/state")
        code, output, _ = self._setup("uninstall", "--purge")
        self.assertEqual(code, 0, output)

    def test_deb_purge_removes_the_state_only_when_it_is_the_packages(self):
        def postrm(action):
            functions = linux_payload.read_install_scriptlet(str(ROOT)).decode("utf-8")
            return self._run(functions + deb_package._POSTRM_DISPATCH, [action])
        state = self._create("var/lib/greencurve/state")
        self.assertIn("purge", postrm("remove")[1])
        self.assertTrue(state.exists())
        unit = self._create(FOREIGN_UNIT)
        postrm("purge")
        self.assertTrue(state.exists())
        unit.unlink()
        postrm("purge")
        self.assertFalse(state.parent.exists())


class LinuxToolTests(unittest.TestCase):
    def setUp(self):
        self.temp = Path(tempfile.mkdtemp(prefix="gc-linux-tools-"))
        self.addCleanup(shutil.rmtree, self.temp, True)

    def test_readmes_enter_the_archive_folder_first(self):
        from release_manifest import release_archive_root
        for name in ("README.md", "README.en.md"):
            text = (ROOT / name).read_text(encoding="utf-8")
            between = text.split("tar xf greencurve-", 1)[1].split("greencurve-setup.sh install", 1)[0]
            self.assertIn(f"cd {release_archive_root('linux')}\n", between, name)

    def test_the_menu_entry_names_no_icon_that_is_not_installed(self):
        script = (ROOT / "tools" / "greencurve-setup.sh").read_text(encoding="utf-8")
        self.assertNotIn("Icon=greencurve", script)

    def _inspect(self, machine):
        for name in ("libnvidia-ml.so.1", "libnvidia-api.so.1"):
            (self.temp / name).write_bytes(b"\x7fELF\x02\x01" + bytes(10) + struct.pack("<HH", 3, machine))
        output = io.StringIO()
        with patch.object(driver_inspect.shutil, "which", return_value=None), redirect_stdout(output):
            code = driver_inspect.inspect_aarch64_driver(
                SimpleNamespace(LLVM_MINGW_NM=str(self.temp / "missing")), str(self.temp))
        return code, output.getvalue()

    def test_a_driver_for_another_architecture_or_unread_is_not_approved(self):
        code, output = self._inspect(62)
        self.assertEqual(code, 1)
        self.assertIn("WRONG ARCHITECTURE", output)
        code, output = self._inspect(183)
        self.assertEqual(code, 1)
        self.assertIn("UNVERIFIED", output)

    def _compare(self, first, second):
        paths = []
        for name, data in (("a.json", first), ("b.json", second)):
            (self.temp / name).write_text(json.dumps(data), encoding="utf-8")
            paths.append(str(self.temp / name))
        output = io.StringIO()
        with patch.object(compare_vf_curves.sys, "argv", ["compare", *paths]), redirect_stdout(output):
            compare_vf_curves.main()
        return output.getvalue()

    def test_missing_points_are_not_counted_as_zero(self):
        points = [{"index": i, "freq_mhz": 1900, "volt_mv": 900, "offset_khz": 0} for i in range(80)]
        output = self._compare({"points": points}, {"points": points})
        self.assertRegex(output, r"Baseline: +0\.0 MHz")
        self.assertIn("equivalent", output)
        output = self._compare({"points": points}, {"points": points[:-1]})
        self.assertIn("equivalent", output)
        self.assertIn("missing in the comparison", output)
        self.assertIn("Total absolute frequency drift: 0 MHz", output)

    def test_another_number_of_fans_is_a_difference(self):
        fan = {"percent": 40, "requested_percent": 40}
        self.assertIn("all fans identical", self._compare({"fans": [fan]}, {"fans": [fan]}))
        for other in ([fan, fan], [], [dict(fan, requested_percent=50)]):
            output = self._compare({"fans": [fan]}, {"fans": other})
            self.assertNotIn("all fans identical", output)
            self.assertIn("*DIFF*", output)
