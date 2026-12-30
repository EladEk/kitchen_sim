# Kitchen Sim • Android 1.0.1 (183) APK • 2026-12-30

## Released source

- `main` after [PR #27](https://github.com/EladEk/kitchen_sim/pull/27), [PR #28](https://github.com/EladEk/kitchen_sim/pull/28), and [PR #29](https://github.com/EladEk/kitchen_sim/pull/29) is `fb5f15630d553d973b788355e07eb4ff8a530078`. StoreVersion is 183 / 1.0.1.
- Hebrew UI uses Noto Sans Hebrew with Roboto fallback. Cabinet bake AO and mobile SSAO were reduced for the white fronts.
- **Startup crash after Unreal splash:** `StudioFonts.cpp` opened the Noto faces with `EFontLoadingPolicy::Inline`. UE 5.9 asserts on filename-based fonts with Inline. Both Regular and Bold faces now use `EFontLoadingPolicy::LazyLoad`, matching the published 183 APK.

## Verification

- Committed the LazyLoad source change before checks. `python3 unreal/Tools/build.py --verify` passed, including staged Noto Sans Hebrew fonts. Four launcher tests passed. `npm test` passed 199/199.
- Windows UE 5.9 reproduced the Inline assert on `-game`, then stayed up after LazyLoad and logged Hebrew font load. The rebuilt APK was published as prerelease [Kitchen Sim for Android 1.0.1 (183)](https://github.com/EladEk/kitchen_sim/releases/tag/android-1.0.1-183): `KitchenSim-arm64.apk`, 226,791,903 bytes, SHA-256 `c28a754dffa68feb3ca8d6327d01adea12e30694e5697e93a9c0a2ca7900e359`. Package `com.eladek.kitchensim`, versionCode 183, versionName 1.0.1, arm64-v8a.
- The earlier crashing draft asset (SHA-256 `b6a39ac57f92bc5da7049e44ca8ab66e4b7a519c93c6f6783e5f17e6389b963e`) was replaced. The 182 draft was left unchanged.
- Clean package from the pre-LazyLoad notes: `/opt/cursor/artifacts/HomeStudio-UE5.9-Android-183-Clean.zip` (82,430,071 bytes, SHA-256 `5db190e6ad8571072750d7c2e142d190225326b2a977553a5e2edaac60db312b`).

## Remaining work

- Install the published 183 APK on an ARM64 Android 10+ phone. Confirm it no longer dies after the Unreal splash, that Hebrew tabs/buttons and RTL work, and that white cabinets no longer look smudged under day light.

---
# Kitchen Sim • Android Hebrew UI + clean white cabinets • 2026-12-30

## Released source

- Branch `cursor/android-hebrew-cabinets-19e1` on `main` (R182 Unreal Android tree). StoreVersion bumped to 183 / 1.0.1.
- **Hebrew `????`:** Cause was missing glyphs in the default Slate Roboto font, not source encoding (UTF-8 `TEXT()` literals verified intact). Added OFL Noto Sans Hebrew under `unreal/Content/Fonts`, runtime Roboto+Hebrew composite font (`StudioFonts.cpp`), culture `he` with full shaping / RTL flow, `/utf-8` for MSVC, FontFace import in `MakeMaterials.py`, and `DirectoriesToAlwaysStageAsUFS=Fonts`.
- **Dirty white cabinets:** Not lightmap UVs (`r.AllowStaticLighting=False`). Cause was strong blotchy baked vertex-colour AO (`lighting.mjs` × material `VertexColor.R`) plus heavy mobile SSAO on flat white `plain` fronts. Softened bake (shorter reach, finer cache, AO floor ≥0.9), lowered SSAO intensity/radius and default mobile AO quality. Asset marker → geometry revision 5.

## Verification

- Committed source before checks. Regenerated StudioData/SourceArt (`geometry 1 • revision 5`). `python3 unreal/Tools/build.py --verify` — Hebrew fonts staged, kitchen/home/building meshes OK, cabinet `base`/`upper` plain AO channel min 230/255. Four launcher unit tests OK. `npm test` 199/199.
- Clean package: `/opt/cursor/artifacts/HomeStudio-UE5.9-Android-HebrewCabinets-Clean.zip` (82,445,432 bytes, SHA-256 `04ca8b0fccc4da57cf2eae9d6284d29d9a450d169971e2855b36a5633f5e9de0`) includes `Content/Fonts`, revision-5 StudioData and `StudioFonts.cpp`.
- Unreal Engine 5.9 is not on this host: C++ compile, FontFace commandlet, cook, APK and on-device Hebrew/cabinet checks remain for a UE 5.9 machine (`Build-Android.bat --refresh` then full package).

## Remaining work

- On UE 5.9 + Android tools: `.\Build-Android.bat --refresh --verify` then `.\Build-Android.bat`. Install APK; confirm Hebrew tabs/buttons render and RTL; confirm white cabinets no longer look smudged under day light at Balanced/Ultra.

---
# Kitchen Sim • First Unreal Engine 5.9 Android build • 2026-12-30

## Released source

- `ebf9ae78f5d4fd4f0ef4136c079b6fdf3f9594d8` on `cursor/unreal-apk-build-fixes-ee21`, based on main `bf371589859f0ae0726629efa0907ee004d2ec18`.
- `unreal/Tools/build.py` now runs the material commandlet with `-AllowCommandletRendering`. With `-nullrhi` UE 5.9 refused to compile `M_plain` because the editor had no renderer.

## Verification

- Committed the fix before testing. Built on Windows with the Epic launcher install of UE 5.9.0 (changelist 61469031) with Android support, Android SDK 36, Build Tools 36.0.0, NDK 27.2.12479018, CMake 3.22.1 and JDK 21. `Build-Android.bat` compiled KitchenSimEditor, generated the materials, passed Turnkey, cooked ASTC and packaged the APK.
- `unreal/Artifacts/Android/KitchenSim-arm64.apk`: 226,785,807 bytes, SHA-256 `c3c677c395a1d379fdcab1d4d1670629ca1e66387cdb5b6a315653ecdf069fb3`. `aapt2`: package `com.eladek.kitchensim`, versionCode 182, versionName 1.0.0, min SDK 29, target SDK 36, arm64-v8a only. `apksigner verify` passed with the v2 scheme and the default debug key.
- The cooked data is inside the APK as `assets/main.obb.png`, so no separate OBB is needed. Its pak holds the seven `StudioData` files. Not yet installed or run on a phone.
- Passed the four launcher tests, `build.py --verify` and all 155 tests in `npm test`.

## Outstanding checks

- Device checks from the Unreal README: frame time, memory, resume from background, Hebrew text direction and touch controls.
- The editor logged shader compiler diagnostics for engine debug materials that reference Niagara; cooking still completed.

---
# Kitchen Sim • Production layout and finished counter levels • 2026-12-30

## Released source

- [46fea8d68](https://github.com/EladEk/kitchen_sim/commit/46fea8d68d01421ffc7c425225ca5d1a1687c026) on `feature/android-studio-r182` and the local archive source `f575ff43a9b278bd5a99d0a5732e0cc24e0a4441` share tree `6f813bc32c14c694af68513f8b53d788668ec98f`.
- Applied the December 27 drawings to both wall runs, openings, floor plans, elevations, utilities and the island in the kitchen, apartment and Unreal export. Preserved the owner's later 2780 mm height over the refrigerator and pantry, including the fixed 40 mm top strip. The active surveyed points are separate from the optional K09 proposal.
- The 120 mm black plinth supports a 770 mm cabinet. The 190, 280 and 300 mm fronts run from top to bottom. Both 12 mm stone tops finish 902 mm above the tile. The gap to the upper cases is 610 mm. The hood is centered over the induction unit.
- The island is 2440 × 900 mm with 1100 mm to the counter and 2500 mm to the pantry. Sheet 4 uses 610 mm end panels. A 10 mm inset of the rear face allows a 300 mm seating overhang and 290 mm at the ends. The joint, internal tray spacing and finish colours are illustrative. The blind corner allowances of 649 and 647 mm are derived from the wall lengths.
- Created `HomeStudio-UE5.9-Android-Production-Clean.zip` with `scripts/export-clean-source.mjs --unreal`. SHA-256 `bd09b5ebc93f85aa1906ff5d69d837753faf8efe0de1e139c9d69bc460f969b2`.

## Verification

- Saved changes before tests. Passed all 199 registered repository tests and all 77 tests across 16 focused suites. Checked the plan and two elevations in both languages with markers on and off. The public, personal and server web builds passed.
- Read the vertex coordinates in both exported mesh files. The four slabs measured 890 to 902 mm from the respective finished floors. The kitchen has 283 mesh sections and 59 actions, the apartment 277 and 64, and the building 110 static sections.
- Verified ZIP integrity, exclusions and packaged asset bytes, then the Android launcher in verification mode, four Python launcher tests, all 108 Clean tests and the web production build from a fresh extraction.
- The [failed Vercel preview](https://vercel.com/eladeks-projects/kitchen-sim/FiNQpjZhnbd37oNkiYvwQXZCpbv1) for `5ca0f5ff5` failed parsing duplicate local declarations of `drain`, `cw` and `cd` in `src/scene.js`. The bindings were separated. [Source preview](https://kitchen-ih6i2ywwf-eladeks-projects.vercel.app) finished with `READY` and a successful GitHub status. The production branch was unchanged.

## Outstanding checks

- A separate run of `src/electrical-interaction.test.mjs` failed 18 legacy assertions about markers, source media and UI controls. All 18 test names also failed in a separate worktree from the pre-change source `736ba4d`. These tests are outside the registered test command. Protected source access remains in place.
- Unreal Engine 5.9 is unavailable here. Compilation, editor material generation, cooking, APK packaging and device performance remain unverified. The accompanying Blender image uses the exported mesh and preview lighting.

---

# Kitchen Sim • Refrigerator wall and pantry • 2026-12-30

## Released source

- [9f711d0a4](https://github.com/EladEk/kitchen_sim/commit/9f711d0a4c0c69b502d3d43c7e5ae9578fc90e02) on `feature/android-studio-r182` and local archive source `79f95298e320458a659e88eb741e18830370865f` share tree `834ed3b4af0fde8351b4598bf0a5e5ab9d90d6c1`. Main and live deployments are unchanged.
- The revised kitchen has a 278 cm ceiling, 12 cm plinth, 262 cm cabinet body and 4 cm fixed closure. The 82 cm upper units align at 192 cm. The 1.9 cm underside trim leaves a 102 × 190.1 cm clear refrigerator opening. The appliance and other rooms retain their original heights.
- Four internal pantry drawers open individually behind the 90° lower door. The spacing of drawers and shelves is illustrative. The walk scene, elevations, kitchen ceiling fixtures and Unreal export use the revised dimensions. The camera frames the whole cabinet run in landscape. Revision 2 invalidates the previous scene export.
- `HomeStudio-UE5.9-Android-278-Clean.zip` was prepared with `scripts/export-clean-source.mjs` and `--unreal`. SHA-256 `a66035ac2ac4fba2f089b720debdddc7664e14a1e59b353400be44ac84e112ef`.

## Verification

- Saved the source before testing. All 196 repository tests passed. Checked both elevation orientations in Hebrew and English with electrical markers on and off. Checked camera framing mathematically at 16:9, 20:9 and 22:9. Inspected an external Blender render of the exported kitchen.
- Checked kitchen door vertices in the open and closed poses, interlocks and data for 58 kitchen actions and 64 apartment actions. The kitchen contains 315,722 triangles, the apartment 606,452 and the building 662,876.
- After extraction, ZIP integrity, private file exclusions, byte comparisons of source and rendering assets, `Build-Android.sh --verify`, four Python launcher tests, all 105 Clean tests, and the public, personal and server web builds passed. The web build emitted non-blocking warnings about bundle sizes and Three.js render-target uniforms.
- A separate copy of the extracted source with both generated directories removed passed `python3 unreal/Tools/build.py --refresh --verify`. The regenerated StudioData and SourceArt directories matched the distributed files byte for byte.

## Remaining work

- Unreal Engine 5.9 is unavailable on this host. C++ compilation, the editor material pass, cooking, APK packaging and Android device testing remain unverified. Run the project launcher on a workstation with the engine and Android tools. Verify camera framing, drawer motion, lighting and frame times on hardware.

---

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
