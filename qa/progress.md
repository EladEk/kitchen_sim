# Kitchen Sim • Unreal yard / cameras / sheets / stairs • 2026-12-30

## Released source

- Branch `cursor/unreal-yard-cameras-stairs-b27a`, stacked on PR #33 (`cursor/unreal-parity-followup-b27a`).
- Asset pipeline revision **8**: yard-tagged home parts and collision, `studio.json` yard/camera/kitchen-sheet metadata, tour stair and duplex rectangles.
- Native UI: חצר (shed/pergola/fence), מצלמות (C1/C2/C3), kitchen plan/elevation sheets, continuous common-stair and duplex-32 height. Version **1.0.4 / 186**.
- Hebrew fonts remain `EFontLoadingPolicy::LazyLoad`. Web app untouched.

## Verification

- Committed source before checks (`a00cc49`). Regenerated StudioData (`geometry 1 • revision 8`).
- `node --test scripts/unreal/tour.test.mjs` — 5/5, including stair rects, duplex flights, yard defaults, three cameras and kitchen sheets.
- `python3 unreal/Tools/build.py --verify` — 8 buildings, **44 unit slots**, 58 furniture kinds, 156 studio overlays, yard/camera/sheet metadata, shed/pergola/fence home tags, 391 door actions.
- `python3 unreal/Tools/test_build.py` — four launcher tests.
- `npm test` — 199/199. Web app source untouched.
- Clean package: `/opt/cursor/artifacts/HomeStudio-UE5.9-Android-Parity-186-Clean.zip` (83,650,559 bytes, SHA-256 `eb9671498ab027398756e095148217061d2763399b2ed07ee06438355a0ff8c7`) includes revision-8 StudioData, `studio.json` yard/camera/kitchen-sheet metadata, and `unreal/PARITY.md`.
- No UE 5.9 Windows worker connected; APK not packaged.

## Remaining work

- UE 5.9 Windows package for APK 1.0.4 (186) and GitHub prerelease when a worker is available.
- On-device: Mali mid-range frame time after yard/camera meshes.

---
# Kitchen Sim • Unreal parity follow-up (doors / map / studio) • 2026-12-30

## Released source

- Branch `cursor/unreal-parity-followup-b27a`, rebased onto `main` after PR #31 merged.
- Web floor plans for building 4102 have **44 floor slots** and **43 unique apartment numbers**. Duplex 32 occupies floors 5 and 6; floor 6 `uniqueUnitCount` is 5 because the directory counts the duplex once. Unreal now exports all 44 slots, including `unit:32:6`.
- Asset pipeline revision **7**: interactive district doors, vector floor maps, `studio.json` rooms/finishes/MEP overlays/solar defaults.
- Native UI: door open/close in the walk, painted tour map with pose, furniture move/resize/snap/clearance/undo/named layouts/import-export, home finishes, kitchen/home service overlays, sun by date and time, personal variants, planning report, photo capture. Version **1.0.3 / 185**.
- Hebrew fonts remain `EFontLoadingPolicy::LazyLoad`. Web app untouched.

## Verification

- Committed source before checks (`b7e9f95`). Regenerated StudioData (`geometry 1 • revision 7`).
- Live web inventory: floors 0–8 slots `4+6+6+6+6+6+6+2+2 = 44`, unique numbers 43, duplex 32 on floor 6.
- `node --test scripts/unreal/tour.test.mjs` — 5/5.
- `python3 unreal/Tools/build.py --verify` — 8 buildings, **44 unit slots**, 58 furniture kinds, 156 studio overlays, 391 door actions, tour map walls on every floor.
- `python3 unreal/Tools/test_build.py` — four launcher tests.
- `npm test` — 199/199.
- Clean package: `/opt/cursor/artifacts/HomeStudio-UE5.9-Android-Parity-185-Clean.zip` (83,635,664 bytes, SHA-256 `34174947b12decc7e28078f421dad6161caa1b2285b210a87ff9834e6e7287c0`) includes revision-7 StudioData, `furniture-catalog.json`, `studio.json`, and `unreal/PARITY.md`.
- PR #31 merged to `main` as `453ee64`. This follow-up is rebased onto `main`.
- No UE 5.9 Windows worker connected; APK not packaged.

## Remaining work

- UE 5.9 Windows package for APK 1.0.3 (185) and GitHub prerelease when a worker is available.
- Yard fence editor, security camera planner, kitchen plan/elevation sheets.
- On-device: Mali mid-range frame time; duplex stair continuous height.

---
# Kitchen Sim • Unreal full parity (district / walk / furniture) • 2026-12-30

## Released source

- Branch `cursor/unreal-full-parity-b27a` stacked on the LazyLoad Hebrew font fix (`cursor/hebrew-font-lazyload-19e1`, PR #30).
- Audit: `unreal/PARITY.md` lists every public + personal web feature vs Unreal.
- Asset pipeline revision **6**: building export keeps 4102 interiors, tags facade shells for the other seven district plots, writes `tour` + `district` + `furniture-catalog.json` from the same modules as the web app (`district-layout`, `building-navigation`, `apartment-editing`).
- Native UI: מתחם tab, סיור (floors/units), מעלית, מפה, ריהוט (catalog add/rotate/delete + device save). Version **1.0.2 / 184**.
- Web app untouched.

## Verification

- Committed source before checks. Regenerated StudioData (`geometry 1 • revision 6`).
- `node --test scripts/unreal/tour.test.mjs` — 4/4.
- `python3 unreal/Tools/build.py --verify` — kitchen/home/building + 8-building tour + 43 units + 58 furniture kinds.
- `python3 unreal/Tools/test_build.py` — four launcher tests.
- `npm test` — 199/199.
- Clean package: `/opt/cursor/artifacts/HomeStudio-UE5.9-Android-Parity-184-Clean.zip` (83,610,310 bytes, SHA-256 `a117c6b9148e172c29fa0f20f2484429d042d16b4800857c834ebfa0824caec6`) includes revision-6 StudioData, `furniture-catalog.json`, and `unreal/PARITY.md`.
- PR: https://github.com/EladEk/kitchen_sim/pull/31 (stacked on #30).

## Remaining work

- UE 5.9 Windows package for APK 1.0.2 (184); no self-hosted UE laptop connected this run.
- Door open/close motions in the district walk; duplex stair continuous height tuning on device.
- Personal MEP / finishes / planning report (deferred in PARITY.md).
- On-device: Mali mid-range frame time with ~90 MB building mesh + shell instances.

---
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
