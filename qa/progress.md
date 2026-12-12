# Progress checkpoint

## Released commit
- Branch: `cursor/mobile-webgpu-visual-perf-4d73`
- Commits: `5487ce9` (tip), `9648840` (main fix)
- Work: Fix mobile WebGPU white ground / black trees, blur, uv1 warnings, KTX2 duplication, and startup/draw cost on Mali (personal entry, building 4102)
- Clean package: `/agent/repos/HomeStudio-R179-Clean.zip` (555 files, rendering assets unchanged)

## Completed
- Preserved `uv1` through `mergeDistrictParts` / indexed merges; added `ensureLightMapUVs` safety net before finish adaptation.
- Shared one `KTX2Loader` per renderer; lightmaps reuse the scans loader; atlas color prefers raster on mobile WebGPU.
- Mobile foliage: physical cutout (no SSS) + explicit `alphaTestNode`; mobile lawn keeps dual photoscan taps but skips the dense blade lattice.
- Raised low-end DPR to 1.25× / presentation budget; single cascade from tier 1 on phones.
- Revision bumped to R179; change notes in `R179-CHANGES.md`.

## Verification
- `npm test`: 179/179 pass.
- `npm run build`: pass (public + personal / SSR).
- Clean export via `scripts/export-clean-source.mjs`: pass.

## Remaining
- Open PR; confirm on-device Mali after deploy (white lawn / black trees / sharpness / uv1 + KTX2 console silence).
