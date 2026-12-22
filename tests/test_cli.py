"""CLI integration tests: subprocesses have no display and use temporary files."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

BINARY = str(Path(sys.argv.pop(1)).resolve())


class CliTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="swapitech-cli-")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.env = os.environ.copy()
        self.env.pop("DISPLAY", None)
        self.env.pop("WAYLAND_DISPLAY", None)
        self.env["XDG_CONFIG_HOME"] = str(self.root / "config")

    def run_cli(self, *args):
        return subprocess.run([BINARY, *map(str, args)], env=self.env, text=True,
                              capture_output=True, timeout=10)

    def make_profiles(self):
        path = self.root / "profiles.json"
        result = self.run_cli("--export-defaults", path)
        self.assertEqual(result.returncode, 0, result.stderr)
        return path

    def test_help_is_headless(self):
        result = self.run_cli("--help")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("--preview", result.stdout)
        self.assertIn("disabled", result.stdout)
        result = self.run_cli("-v")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("0.1.0", result.stdout)
        result = self.run_cli("--not-a-command")
        self.assertEqual(result.returncode, 2)
        self.assertIn("Unknown option", result.stderr)

    def test_inspection_is_read_only_and_targeted(self):
        result = self.run_cli("--inspect")
        self.assertEqual(result.returncode, 0, result.stderr)
        data = json.loads(result.stdout)
        self.assertEqual(data["target"], "30fa:1701")
        self.assertIs(data["hardware_writes"], False)
        for item in data["devices"]:
            self.assertIn("30FA:1701", item["hid_path"].upper())
            self.assertIs(item["settings_known"], False)
        self.assertFalse((self.root / "config").exists())

    def test_export_validate_and_preview_do_not_mutate(self):
        path = self.make_profiles()
        before = hashlib.sha256(path.read_bytes()).digest()
        self.assertEqual(self.run_cli("--validate", path).returncode, 0)
        result = self.run_cli("--preview", path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("07 09 10 a8 0f 00 00 00", result.stdout.lower())
        self.assertIn("07 09 10 00 0f 00 00 00", result.stdout.lower())
        self.assertEqual(hashlib.sha256(path.read_bytes()).digest(), before)
        self.assertFalse((self.root / "config").exists())
        result = self.run_cli(f"--preview={path}", "--profile=2")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Game 1", result.stdout)

    def test_export_never_overwrites(self):
        path = self.make_profiles()
        before = path.read_bytes()
        result = self.run_cli("--export-defaults", path)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(path.read_bytes(), before)

    def test_invalid_and_oversized_input(self):
        path = self.root / "invalid.json"
        path.write_text('{"schema_version": 99}')
        self.assertNotEqual(self.run_cli("--validate", path).returncode, 0)
        path.write_bytes(b"x" * (2 * 1024 * 1024))
        self.assertNotEqual(self.run_cli("--validate", path).returncode, 0)

    def test_unsafe_left_click_rejected(self):
        path = self.make_profiles()
        data = json.loads(path.read_text())
        data["profiles"][0]["buttons"][0] = "right_click"
        path.write_text(json.dumps(data))
        result = self.run_cli("--validate", path)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("left", result.stderr.lower())

    def test_invalid_profile_and_unsupported_apply(self):
        path = self.make_profiles()
        self.assertNotEqual(self.run_cli("--preview", path, "--profile", "0").returncode, 0)
        self.assertNotEqual(self.run_cli("--preview", path, "--profile", "5").returncode, 0)
        self.assertNotEqual(self.run_cli("--inspect", "--validate", path).returncode, 0)
        # Start in a headless CLI mode so no display or actual device is involved.
        self.assertNotEqual(self.run_cli("--inspect", "--apply").returncode, 0)


if __name__ == "__main__":
    unittest.main()
