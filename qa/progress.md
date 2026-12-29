# Android • Unreal Engine 5.9

- Base main: d2bdefc (R181). Branch: feature/android-studio-r182.
- Requested target changed to native UE 5.9. Removed the superseded Android WebView prototype from this branch.
- Project and packaging configuration committed. Asset conversion, game module, controls, lighting and build tooling in progress.
- No licensed editor/Android build installation in this workspace. User requested project and build script. No APK or device validation claimed.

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

