"""Offline checks for the build launcher. No editor or Android SDK needed."""
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import build


class LauncherTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="test studio ")
        self.addCleanup(temp.cleanup)
        self.project = Path(temp.name) / "Kitchen Sim"
        self.project.mkdir()
        self.engine = Path(temp.name) / "UE 5.9" / "Engine"
        self.batch = self.engine / "Build" / "BatchFiles"
        self.batch.mkdir(parents=True)
        self.version = self.engine / "Build" / "Build.version"
        self.version.write_text(json.dumps(dict(MajorVersion=5, MinorVersion=9)))

    def test_only_59(self):
        self.assertEqual(build.resolve_engine(self.engine.parent), self.engine)
        self.assertEqual(build.resolve_engine(self.engine), self.engine)
        self.version.write_text(json.dumps(dict(MajorVersion=5, MinorVersion=8)))
        with self.assertRaisesRegex(RuntimeError, "5.9"):
            build.resolve_engine(self.engine.parent)

    def test_doors_and_dependencies(self):
        def validate(deps):
            return build.verify_actions({"actions": [{"id": k, "needs": v} for k, v in deps]})
        self.assertEqual(validate([("a", ["b"]), ("b", [])]), {"a", "b"})
        for invalid in [[("a", ["b"])], [("a", ["b"]), ("b", ["a"])], [("a", []), ("a", [])]]:
            with self.assertRaises(RuntimeError):
                validate(invalid)

    def tools(self, win):
        for path in (self.batch / ("Build.bat" if win else "Linux/Build.sh"),
                     self.batch / ("RunUAT.bat" if win else "RunUAT.sh"),
                     self.engine / "Binaries" / ("Win64/UnrealEditor-Cmd.exe" if win else "Linux/UnrealEditor")):
            path.parent.mkdir(parents=True, exist_ok=True)
            path.touch()

    def test_material_error_stops_package(self):
        self.tools(False)
        saved = self.project / "Saved"
        saved.mkdir()
        # A marker from a previous run must never make a failed commandlet pass.
        (saved / "StudioMaterials.ready").write_text("5.9")
        with patch.multiple(build, PROJECT=self.project, WIN=False), patch.object(build, "run") as runner:
            with self.assertRaisesRegex(RuntimeError, "Material generation"):
                build.package(self.engine, False)
            self.assertEqual(runner.call_count, 2)

    def test_argv_for_both_hosts_and_stale_output(self):
        for win in (False, True):
            self.tools(win)
            calls = []

            def record(*args):
                calls.append(list(map(str, args)))
                if "-run=pythonscript" in args:
                    (self.project / "Saved" / "StudioMaterials.ready").write_text("5.9")

            with patch.multiple(build, PROJECT=self.project, WIN=win, run=record), patch("builtins.print"):
                build.package(self.engine, True)
                self.assertEqual(len(calls), 2)
                self.assertEqual(calls[0][2], "Win64" if win else "Linux")
                self.assertIn("-script=" + str(self.project / "Tools" / "MakeMaterials.py"), calls[1])
                calls.clear()
                previous = self.project / "Artifacts" / "Android" / "old.apk"
                previous.parent.mkdir(parents=True, exist_ok=True)
                previous.touch()
                with self.assertRaisesRegex(RuntimeError, "No new ARM64"):
                    build.package(self.engine, False)
                self.assertEqual(calls[2][1], "Turnkey")
                self.assertEqual(calls[3][1], "BuildCookRun")
                self.assertIn("-cookflavor=ASTC", calls[3])
                self.assertIn("-archivedirectory=" + str(previous.parent), calls[3])


if __name__ == "__main__":
    unittest.main()
