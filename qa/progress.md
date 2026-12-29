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

## Android R182 · feature/android-studio-r182
- Base release R181 at d2bdefc. Added Android 10+ Activity, resource isolation, native PNG export and Gradle configuration.
- In progress: offline bundle, touch design, real-time rendering, build and verification. No release or device test yet.
