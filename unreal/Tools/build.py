"""Build the editor module, generate native assets and package the Android application."""
import argparse
import json
import os
import platform
import shutil
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent
REPO = PROJECT.parent
UPROJECT = PROJECT / "KitchenSim.uproject"
DATA = PROJECT / "Content" / "StudioData"
ART = PROJECT / "SourceArt"
WIN = platform.system() == "Windows"


def run(*args, cwd=PROJECT):
    command = [str(arg) for arg in args]
    print("+", subprocess.list2cmdline(command), flush=True)
    subprocess.run(command, cwd=cwd, check=True)


def require(condition, message):
    if not condition:
        raise RuntimeError(str(message))


def verify_assets():
    scans = json.loads((ART / "scans.json").read_text(encoding="utf-8"))
    require(scans, "Missing furniture materials")
    for maps in scans.values():
        for tex in maps.values():
            require((ART / (tex + ".png")).is_file(), tex)
    for family in ("Wood", "Stone", "Plaster", "Floor"):
        for suffix in ("Normal", "Rough"):
            require((ART / (family + suffix + ".jpg")).is_file(), family + suffix)
    for path in ("WoodColour.jpg", "StoneColour.jpg", "FloorColour.png", "RoomProbe.hdr"):
        require((ART / path).stat().st_size > 256, path)
    for scene in ("kitchen", "home", "building"):
        manifest = json.loads((DATA / (scene + ".json")).read_text(encoding="utf-8"))
        require(manifest["format"] == 1 and manifest["stride"] == 48, "Incompatible mesh format")
        require(manifest["views"] and manifest["sections"], "Empty scene " + scene)
        actions = {a["id"] for a in manifest["actions"]}
        animated = set()
        at = 0
        with (DATA / (scene + ".mesh")).open("rb") as stream:
            for part in manifest["sections"]:
                count, indices = part["vertices"], part["indices"]
                require(part["offset"] == at and count >= 3 and indices % 3 == 0, "Invalid mesh section")
                require(len(part["from"]) == len(part["to"]) == 10, "Invalid transforms")
                if part["action"] and part["from"] != part["to"]:
                    animated.add(part["action"])
                if part["family"].startswith("scan"):
                    require(part["family"] in scans, "Unresolved PBR set")
                stream.seek(count * 48, 1)
                raw = stream.read(indices * 4)
                require(len(raw) == indices * 4 and max(i[0] for i in struct.iter_unpack("<I", raw)) < count,
                        "Invalid triangle index")
                at += count * 48 + indices * 4
            require(stream.read(1) == b"", "Trailing mesh bytes")
        require(animated == actions, "Missing animation in " + scene + ": " + str(actions ^ animated))
        print(f"{scene}: {len(manifest['sections'])} sections, {len(actions)} actions, {at:,} bytes")


def bake():
    npm = shutil.which("npm")
    require(npm, "Node.js 22.12+ and npm are needed to rebuild the source art")
    run(npm, "ci", "--no-audit", "--no-fund", cwd=REPO)
    run(npm, "ci", "--ignore-scripts", "--no-audit", "--no-fund", cwd=REPO / "scripts" / "unreal")
    run(npm, "run", "unreal:assets", cwd=REPO)


def resolve_engine(value):
    base = Path(value or os.environ.get("UE_ROOT") or (
        "C:/Program Files/Epic Games/UE_5.9" if WIN else str(Path.home() / "UE_5.9"))).expanduser().resolve()
    engine = base if base.name == "Engine" else base / "Engine"
    info = engine / "Build" / "Build.version"
    require(info.is_file(), "Unreal 5.9 not found. Set UE_ROOT to the folder containing Engine, or use --engine PATH.")
    build = json.loads(info.read_text(encoding="utf-8-sig"))
    require((build["MajorVersion"], build["MinorVersion"]) == (5, 9), "Expected Unreal Engine 5.9.x")
    return engine


def package(engine, editor_only):
    host = "Win64" if WIN else "Linux"
    batch = engine / "Build" / "BatchFiles"
    build = batch / ("Build.bat" if WIN else "Linux/Build.sh")
    uat = batch / ("RunUAT.bat" if WIN else "RunUAT.sh")
    editor = engine / "Binaries" / host / ("UnrealEditor-Cmd.exe" if WIN else "UnrealEditor")
    project = "-project=" + str(UPROJECT)
    for file in (build, uat, editor):
        require(file.is_file(), "Missing Unreal tool " + str(file))
    run(build, "KitchenSimEditor", host, "Development", project, "-WaitMutex", "-NoHotReloadFromIDE")
    ready = PROJECT / "Saved" / "StudioMaterials.ready"
    ready.parent.mkdir(exist_ok=True)
    ready.unlink(missing_ok=True)
    run(editor, UPROJECT, "-run=pythonscript", "-script=" + str(PROJECT / "Tools" / "MakeMaterials.py"),
        "-unattended", "-nop4", "-nosplash", "-nullrhi", "-stdout", "-FullStdOutLogOutput")
    require(ready.is_file() and ready.read_text().strip() == "5.9", "Material generation did not complete")
    if editor_only:
        print("Editor project ready:", UPROJECT)
        return
    run(uat, "Turnkey", "-command=VerifySdk", "-platform=Android", project, "-unattended")
    out = PROJECT / "Artifacts" / "Android"
    out.mkdir(parents=True, exist_ok=True)
    before = {p: p.stat().st_mtime_ns for p in out.rglob("*.apk")}
    run(uat, "BuildCookRun", project, "-platform=Android", "-cookflavor=ASTC", "-clientconfig=Development",
        "-nop4", "-utf8output", "-unattended", "-build", "-cook", "-stage", "-pak", "-package",
        "-archive", "-archivedirectory=" + str(out))
    fresh = [p for p in out.rglob("*.apk") if before.get(p) != p.stat().st_mtime_ns]
    for apk in fresh:
        with zipfile.ZipFile(apk) as archive:
            entries = archive.namelist()
            if "lib/arm64-v8a/libUnreal.so" in entries and "AndroidManifest.xml" in entries:
                require(archive.testzip() is None, "Corrupt APK")
                print("Verified Android ARM64 package:", apk)
                return
    raise RuntimeError("No new ARM64 Unreal APK was found in " + str(out))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", help="Unreal 5.9 root, defaults to UE_ROOT")
    parser.add_argument("--refresh", action="store_true", help="Regenerate the data from repository geometry")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--verify", action="store_true", help="Verify prepared data without Unreal")
    mode.add_argument("--editor-only", action="store_true", help="Build the editor module and materials, skip APK")
    mode.add_argument("--plan", action="store_true", help="Print the build sequence, no tools executed")
    args = parser.parse_args()
    if args.plan:
        print("Source preparation -> verify meshes -> UE 5.9 editor build -> PBR materials -> Android Turnkey -> ASTC APK")
        return
    if args.refresh or not (DATA / "version.txt").exists():
        bake()
    verify_assets()
    if not args.verify:
        require(platform.system() in ("Linux", "Windows"), "Use Windows or Linux")
        package(resolve_engine(args.engine), args.editor_only)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.CalledProcessError, zipfile.BadZipFile) as error:
        print("Build stopped:", error, file=sys.stderr)
        sys.exit(1)
