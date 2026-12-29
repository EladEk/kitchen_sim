# Kitchen Sim for Android • Unreal Engine 5.9 • 2026-12-29

## Source checkpoint

- Branch `feature/android-studio-r182` based on `main` at `d2bdefc` (R181).
- Published source commit [9d19a9161](https://github.com/EladEk/kitchen_sim/commit/9d19a916137c4e83e95ffb58027b0cffbd412f89) uses tree `167d66621d1afd702d55a8e1401e0781b34154b4`. The local archive source `9a2256dfa78c` uses the identical tree.
- Delivered as a project and build scripts. The branch is separate from main. No deployment or binary Android release.
- Native C++ / Slate, three scenes, 26 camera presets, 54 kitchen mechanisms and 64 apartment mechanisms. Touch orbit, pan, zoom, room walk with plan-based obstacles, configurable finishes, lighting, detail settings and local preferences. The previous WebView experiment was removed.
- Offline asset conversion preserves the original cabinet and apartment layouts. Added switchable island accessories, a dark plinth, imported surface maps, vertex light channels and an HDR room probe. The original site remains available separately.
- `unreal/README.md` documents the Windows and Linux launcher, packaging and device checks.

## Verification

- Project source was saved before checks. An initial test using an install without postinstall missed the Three.js shadow patch (186/187). Reinstalled via npm ci with the existing patches enabled. The full suite passed 187/187. Public and personal web builds plus SSR succeeded.
- Native preparation from the repository passed `python3 unreal/Tools/build.py --refresh --verify`. Checked texture references, vertex data, indices, all 118 moving actions, dependencies, wall references and room starting positions. Kitchen 306,078 triangles, apartment 605,180, building 662,876.
- Python syntax, shell syntax and four launcher unit tests passed. Windows and Linux invocations were simulated. Real editor preflight correctly reported the missing Unreal installation. An external Blender render of the kitchen checked geometry and finishes separately.
- Clean distribution `HomeStudio-UE5.9-Android-Clean.zip` generated with `scripts/export-clean-source.mjs` and `--unreal`. SHA-256 `680f7d3095bbac0dca1fe3033d307a14fda9a27dad2a6c6126c345deb4335388`.
- ZIP integrity, 650-file boundary check, rendering asset comparison and standalone data checks passed. Fresh extraction passed 96/96 web tests, 4/4 launcher tests and the web build. Refresh from the Clean source reproduced the identical scene and source art files.

## Remaining work

- UE 5.9 is unavailable on the current host. UnrealHeaderTool, C++ compilation, the in-editor material commandlet, cooking and APK packaging have not been executed. No Android performance, visual quality, input or on-device verification is claimed.
- On an equipped host, run the launcher and check the three scenes on ARM64 hardware, including touch actions, frame times, memory, Hebrew text, shadows and lighting. The web floor-plan editor, utility layers, document access and floor-to-floor exploration remain outside this port.

# Progress checkpoint

## Released commit
- Branch: `cursor/default-webgl2-engine-1acf`
- Work: R181 — default graphics engine is WebGL2 (light), WebGPU remains selectable
- Commits: `72d6464`, `e8f72fd`; PR #24
- Prior: R180 (`51daa5a` / PR #23) fixed black trees on Mali Gen-5

## Completed
- Preference default / migration version bumped from R163 `auto` (WebGPU-first) to R181 `webgl2`.
- Explicit forced-WebGPU preferences are preserved across the one-time migration.
- Options UI: WebGL2 listed first as “ברירת מחדל קלה”; WebGPU labelled “מנוע כבד”; help text states the light default and how to switch.
- Failure recovery toggle switches between WebGL2 and forced WebGPU.
- Tests in `public-view/default-engine-r181.test.mjs` cover default, migration, persistence, renderer mode honouring, and Hebrew labels.

## Verification
- `npm test`: 187/187 pass.
- `npm run build`: pass (public + personal / SSR); baseline revision R181.
- Built public bundle includes Hebrew labels “ברירת מחדל קלה” / “מנוע כבד”.
- Clean export: `/opt/cursor/artifacts/HomeStudio-R181-Clean.zip` via `scripts/export-clean-source.mjs`.

## Remaining
- Wait for PR #24 CI / review.
