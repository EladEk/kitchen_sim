"""Build the editor module, generate native assets and package the Android application."""
import argparse
import json
import math
import os
import re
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
ASSET_VERSION = "Kitchen Sim UE5.9 • geometry 1 • revision 9"


def current_assets():
    marker = DATA / "version.txt"
    return marker.is_file() and marker.read_text(encoding="utf-8").strip() == ASSET_VERSION


def run(*args, cwd=PROJECT):
    command = [str(arg) for arg in args]
    print("+", subprocess.list2cmdline(command), flush=True)
    subprocess.run(command, cwd=cwd, check=True)


def require(condition, message):
    if not condition:
        raise RuntimeError(str(message))


def verify_actions(manifest):
    actions = {a["id"]: a["needs"] for a in manifest["actions"]}
    require(len(actions) == len(manifest["actions"]) and "" not in actions, "Invalid action IDs")
    resolved = set()
    while len(resolved) < len(actions):
        ready = {name for name, needs in actions.items() if set(needs) <= resolved} - resolved
        require(ready, "Dependency cycle or unknown prerequisite")
        resolved.update(ready)
    return resolved


def check_walk(manifest, actions):
    plan = manifest["walk"]
    radius = plan["radius"]
    require(radius > 0 and plan["blocks"], "Invalid walking plan")

    def inside(key, x, y):
        a, b, c, d = plan[key]
        return a <= x <= c and b <= y <= d

    for view in manifest["views"][1:]:
        x, y, _ = view["eye"]
        require(inside("entry", x, y) or (inside("plot", x, y) and not inside("outside", x, y)),
                "Camera outside apartment plot")
        for block in plan["blocks"]:
            a, b, c, d = block["bounds"]
            key = block["action"]
            require(a <= c and b <= d and (not key or key in actions), "Invalid wall or door")
            if key.startswith("shutter:"):
                continue
            dx, dy = x - max(a, min(c, x)), y - max(b, min(d, y))
            require(dx*dx + dy*dy >= radius*radius, "Camera collides at " + view["name"])


def verify_production(manifest):
    plan, room, island = manifest["production"], manifest["room"], manifest["island"]
    for side in ("long", "short"):
        at = 0
        for unit in plan[side]:
            pos = unit["x"] if side == "long" else room[side] - unit["z"] - unit["w"]
            require(at == pos, "Gap or overlap in " + side)
            at += unit["w"]
        require(at == room[side], "Wall does not close")
    require(room["worktop"] == room["plinth"] + sum(plan["drawers"]) + room["stone"] == 902,
            "Incorrect countertop height")
    require(room["upperBottom"] + room["upperHeight"] + room["closure"] == plan["soffit"]["bottom"],
            "Incorrect soffit height")
    hob = next(m for m in plan["long"] if m["id"] == "hob")
    require(plan["uppers"][2]["x"] == hob["x"] and plan["uppers"][2]["w"] == hob["w"],
            "Hood is off centre")
    require(island["depth"] - island["backFace"] == 300 and island["endDepth"] == 610
            and island["z"] - room["counterDepth"] == 1100 and island["x"] - room["sideDepth"] == 2500,
            "Incorrect island clearance")


def verify_heights(scene, manifest, stream):
    # Static vertices are already in world coordinates, in centimetres.
    heights = {name: [] for name in ("tile", "counter", "island")}
    for part in manifest["sections"]:
        key = part.get("measure")
        if key not in heights:
            continue
        require(not part["action"], "Height datum cannot be animated")
        stream.seek(part["offset"])
        data = stream.read(48 * part["vertices"])
        heights[key].extend(z for z, in struct.iter_unpack("<8xf36x", data))
    require(all(heights.values()), "Missing height datum in " + scene)
    floor = max(heights["tile"])
    for name in ("counter", "island"):
        bottom, top = [round((f(heights[name]) - floor) * 10, 2) for f in (min, max)]
        require([bottom, top] == [890, 902], f"{scene} {name} measured {bottom} to {top} mm")
        print(f"{scene} {name} above tile {bottom} to {top} mm")


def verify_tall_run(manifest, raw_mesh):
    """Check cooked-input vertices in Unreal centimetres, including both hinge poses."""
    run = manifest["tallRun"]
    require(run["ceiling"] == manifest["room"]["height"] == run["top"] + run["closure"] and
            run["split"] == run["top"] - run["upperHeight"] == run["clearHeight"] + run["trim"] and
            run["plinth"] + run["body"] == run["top"], "Inconsistent ceiling closure")
    needs = {a["id"]: a["needs"] for a in manifest["actions"]}
    for i in range(run["pantryDrawers"]):
        require(needs.get(f"pantry:internal-{i}") == ["pantry:lower-door"], "Pantry interlock missing")
    for key, role in (("fridge:upper-door-left", "upper"), ("fridge:upper-door-right", "upper"),
                      ("pantry:upper-door", "base"), ("pantry:lower-door", "base")):
        matches = [part for part in manifest["sections"] if part["action"] == key and part["role"] == role]
        require(len(matches) == 1, "Missing or duplicate cabinet front " + key)
        part = matches[0]
        raw_mesh.seek(part["offset"])
        zs = [z for z, in struct.iter_unpack("<8xf36x", raw_mesh.read(48 * part["vertices"]))]
        lower = key == "pantry:lower-door"
        lo, hi = (run["plinth"], run["split"]) if lower else (run["split"], run["top"])
        for pose in (part["from"], part["to"]):
            require(abs(pose[3])+abs(pose[4]) < 1e-6, "Expected vertical hinge for " + key)
            ends = [round(10 * (pose[2] + pose[9] * z)) for z in (min(zs), max(zs))]
            require(ends == [lo + 2, hi - 2], "Misaligned tall-unit front " + key)


def verify_hebrew_fonts():
    """Confirm the packaged TTF files exist and look like Noto Sans Hebrew."""
    fonts = PROJECT / "Content" / "Fonts"
    for face in ("NotoSansHebrew-Regular.ttf", "NotoSansHebrew-Bold.ttf"):
        path = fonts / face
        require(path.is_file() and path.stat().st_size > 1024, "Missing UI font " + face)
        data = path.read_bytes()
        require(data[:4] in (b"\x00\x01\x00\x00", b"OTTO") and b"cmap" in data,
                face + " is not a TrueType/OpenType font")
        # Font 'name' records store the family as UTF-16BE.
        labeled = (
            b"Noto Sans Hebrew" in data or b"NotoSansHebrew" in data or
            "Noto Sans Hebrew".encode("utf-16-be") in data or
            "NotoSansHebrew".encode("utf-16-be") in data
        )
        require(labeled, face + " does not identify as Noto Sans Hebrew")
    require((fonts / "OFL.txt").is_file(), "Missing SIL Open Font License for Noto Sans Hebrew")
    print("Hebrew UI fonts: Noto Sans Hebrew Regular/Bold staged under Content/Fonts")


def verify_assets():
    info = json.loads(UPROJECT.read_text(encoding="utf-8"))
    require(info["EngineAssociation"] == "5.9", "Project is not targeting Unreal Engine 5.9")
    require(current_assets(),
            "Bake incomplete or incompatible. Rebuild with --refresh")
    verify_hebrew_fonts()
    scans = json.loads((ART / "scans.json").read_text(encoding="utf-8"))
    require(scans, "Missing furniture materials")
    for name, maps in scans.items():
        require(re.fullmatch(r"scan[0-9a-f]{12}", name) and "Colour" in maps, "Invalid PBR material")
        for tex in maps.values():
            require(re.fullmatch(r"Tex[0-9a-f]{16}(Colour|Normal|ORM)", tex) and
                    (ART / (tex + ".png")).stat().st_size > 64, tex)
    for family in ("Wood", "Stone", "Plaster", "Floor"):
        for suffix in ("Normal", "Rough"):
            require((ART / (family + suffix + ".jpg")).is_file(), family + suffix)
    for path in ("WoodColour.jpg", "StoneColour.jpg", "FloorColour.png", "RoomProbe.hdr"):
        require((ART / path).stat().st_size > 256, path)
    catalog = json.loads((DATA / "furniture-catalog.json").read_text(encoding="utf-8"))
    require(catalog.get("format") == "KitchenSimFurnitureCatalog" and len(catalog.get("kinds", [])) >= 50,
            "Furniture catalog missing or incomplete")
    require(len(catalog.get("categories", [])) == 8, "Expected eight furniture categories")
    print(f"furniture catalog: {len(catalog['kinds'])} kinds, {len(catalog['categories'])} categories")
    library = json.loads((DATA / "furniture-library.json").read_text(encoding="utf-8"))
    require(library.get("format") == "KitchenSimFurnitureLibrary" and library.get("models"),
            "Furniture GLB library missing")
    require((DATA / "furniture-library.mesh").stat().st_size > 1024, "Furniture library mesh missing")
    for scope in ("4102__0__4.json", "home.json"):
        layout = json.loads((DATA / "furniture-layouts" / scope).read_text(encoding="utf-8"))
        require(layout.get("format") == "KitchenSimFurnitureLayout" and len(layout.get("items", [])) >= 8,
                "Default furniture layout missing: " + scope)
    print(f"furniture library: {len(library['models'])} GLB models, "
          f"{len(json.loads((DATA / 'furniture-layouts' / 'home.json').read_text(encoding='utf-8'))['items'])} default pieces")
    studio = json.loads((DATA / "studio.json").read_text(encoding="utf-8"))
    require(studio.get("format") == "KitchenSimStudio" and studio.get("overlays") and studio.get("rooms"),
            "Studio overlay/finish manifest missing")
    require(studio.get("yard", {}).get("defaults", {}).get("shed") and studio.get("yard", {}).get("fenceRuns"),
            "Yard editor defaults missing from studio.json")
    require(len(studio.get("cameras", {}).get("defaults", [])) == 3 and studio.get("cameras", {}).get("targets"),
            "Security camera planner data missing from studio.json")
    require(studio.get("kitchenSheet", {}).get("long") and studio.get("kitchenSheet", {}).get("short"),
            "Kitchen plan/elevation sheet data missing from studio.json")
    print(f"studio overlays: {len(studio['overlays'])} points, {len(studio['rooms'])} rooms")

    for scene in ("kitchen", "home", "building"):
        manifest = json.loads((DATA / (scene + ".json")).read_text(encoding="utf-8"))
        require(manifest["format"] == 1 and manifest["stride"] == 48, "Incompatible mesh format")
        require(manifest["views"] and manifest["sections"], "Empty scene " + scene)
        actions = verify_actions(manifest)
        if scene == "home":
            check_walk(manifest, actions)
            require(any(block.get("yard") == "shed" for block in manifest["walk"]["blocks"]),
                    "Home walk plan needs shed collision tags")
            require(any(part.get("yard") == "shed" for part in manifest["sections"]),
                    "Home bake needs shed-tagged parts for the yard editor")
            require(any(part.get("yard") == "pergola" for part in manifest["sections"]),
                    "Home bake needs pergola-tagged parts for the yard editor")
            require(any(part.get("yard") == "fence" for part in manifest["sections"]),
                    "Home bake needs fence-tagged parts for the yard editor")
        if scene == "building":
            tour = manifest.get("tour") or {}
            district = manifest.get("district") or tour.get("district") or []
            require(len(district) == 8, "District must list all eight buildings")
            require({b["id"] for b in district} ==
                    {"4102", "4101", "4093", "4092", "4103", "3461", "3471", "4091"},
                    "Unexpected district building ids")
            require(tour.get("levels") == 9 and len(tour.get("floors", [])) == 9, "Tour floors incomplete")
            units = sum(len(f.get("units", [])) for f in tour["floors"])
            require(units == 44, f"Expected 44 apartment floor slots, got {units}")
            require(tour.get("unitSlots") == 44 and tour.get("uniqueUnits") == 43,
                    "Tour unit totals must match the web floor plans")
            require(any(u.get("number") == 32 and u.get("duplexUpper") for u in tour["floors"][6]["units"]),
                    "Duplex 32 upper floor slot missing")
            require(tour.get("defaultDestination") == "unit:4:0", "Default tour destination")
            require(any(d.get("id") == "unit:4:0" for d in tour.get("destinations", [])),
                    "Missing apartment 4 destination")
            require(any(d.get("id") == "unit:32:6" for d in tour.get("destinations", [])),
                    "Missing duplex 32 upper destination")
            require(any(part.get("shell") for part in manifest["sections"]),
                    "Building export needs shell-tagged exterior parts for district copies")
            require(any(a["id"].startswith("door:") for a in manifest.get("actions", [])),
                    "Building tour needs interactive door actions")
            require(any(f.get("map", {}).get("walls") for f in tour["floors"]),
                    "Tour map geometry missing")
            require(all(f.get("stair") for f in tour["floors"]),
                    "Common stair rectangles missing from the tour")
            require(tour["floors"][5].get("duplex") and tour["floors"][6].get("duplex"),
                    "Duplex private stair missing on floors 5 and 6")
            print(f"building tour: {len(district)} buildings, {units} unit slots, "
                  f"{sum(len(f.get('blocks', [])) for f in tour['floors'])} walk blocks")
        if scene == "kitchen":
            require(manifest["paints"] and manifest["stones"] and actions, "Missing kitchen options")
            require({"base", "upper", "stone"} <= {part["role"] for part in manifest["sections"]},
                    "Missing configurable finishes")
        animated = set()
        at = 0
        with (DATA / (scene + ".mesh")).open("rb") as stream:
            for part in manifest["sections"]:
                count, indices = part["vertices"], part["indices"]
                require(part["offset"] == at and count >= 3 and indices >= 3 and indices % 3 == 0, "Invalid mesh section")
                require(len(part["from"]) == len(part["to"]) == 10, "Invalid transforms")
                for pose in (part["from"], part["to"]):
                    require(all(map(math.isfinite, pose)) and min(map(abs, pose[7:])) > 0, "Bad transform")
                require(not part["action"] or part["action"] in actions, "Unknown animated part")
                if part["action"] and part["from"] != part["to"]:
                    animated.add(part["action"])
                if part["family"].startswith("scan"):
                    require(part["family"] in scans, "Unresolved PBR set")
                else:
                    require(part["family"] in {"plain", "wood", "floor", "stone", "plaster"}, "Bad material")
                vertices = stream.read(count * 48)
                require(len(vertices) == count * 48, "Truncated vertex data")
                for vertex in struct.iter_unpack("<11f4x", vertices):
                    if not all(map(math.isfinite, vertex)):
                        raise RuntimeError("Invalid position, UV or tangent")
                if scene == "kitchen":
                    # Byte 44 is baked AO in the red channel; white cabinets need a high floor.
                    ao_bytes = [vertices[i * 48 + 44] for i in range(count)]
                    if part.get("role") in {"base", "upper"} and part.get("family") == "plain":
                        require(min(ao_bytes) >= 220,
                                "Cabinet AO too dark on " + part.get("action", part.get("role", "?")))
                raw = stream.read(indices * 4)
                require(len(raw) == indices * 4 and max(i[0] for i in struct.iter_unpack("<I", raw)) < count,
                        "Invalid triangle index")
                at += count * 48 + indices * 4
            require(stream.read(1) == b"", "Trailing mesh bytes")
            if scene in ("kitchen", "home"):
                verify_heights(scene, manifest, stream)
            if scene == "kitchen":
                verify_production(manifest)
                verify_tall_run(manifest, stream)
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
        "-unattended", "-nop4", "-nosplash", "-AllowCommandletRendering", "-stdout", "-FullStdOutLogOutput")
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
    if args.refresh or not current_assets():
        bake()
    verify_assets()
    if not args.verify:
        require(platform.system() in ("Linux", "Windows"), "Use Windows or Linux")
        package(resolve_engine(args.engine), args.editor_only)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, TypeError, KeyError, RuntimeError, subprocess.CalledProcessError, zipfile.BadZipFile) as error:
        print("Build stopped:", error, file=sys.stderr)
        sys.exit(1)
