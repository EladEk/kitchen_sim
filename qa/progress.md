# Progress checkpoint

## Released commit
- Branch: `cursor/black-trees-mali-webgpu-4d73`
- Work: R180 follow-up — fix black trees still present on Mali Gen-5 after R179
- Prior: R179 (`e2a0ee0` / PR #22) fixed uv1, KTX2 sharing, preferRaster alpha, SSS→Physical foliage, DPR/startup

## Completed
- Root cause of remaining black trees: mobile foliage still used Physical + `reliefNormal` (screen-space derivatives) on thin impostor cards, and tree/shrub cutouts still cast/received the sun cascade so Mali self-shadowed them to solid black. PreferRaster had already restored cutout shapes.
- Mobile foliage → lit `MeshStandardNodeMaterial` cutout, geometry normals (no relief), modest impostor albedo lift, map-alpha opacity/alphaTest retained.
- Finish adapter + realistic-props disable cast/receive on phone alpha foliage (contact footprints remain); fewer shadow draws for first-frame sync pipelines.
- Revision bumped to R180; notes in `R180-CHANGES.md`.

## Verification
- `npm test`: 182/182 pass.
- `npm run build`: pass (public + personal / SSR); baseline revision 180.
- Clean export: `/opt/cursor/artifacts/HomeStudio-R180-Clean.zip` via `scripts/export-clean-source.mjs`.
- Commit: `fba8a87` on `cursor/black-trees-mali-webgpu-4d73`; PR #23.

## Remaining
- Confirm on-device Mali that tree crowns show green impostor albedo (not black silhouettes).
