# Progress checkpoint

## Released commit
- Branch: `cursor/mobile-webgpu-visual-perf-4d73`
- Work: Fix mobile WebGPU white ground / black trees, blur, uv1 warnings, KTX2 duplication, and startup/draw cost on Mali (personal entry, building 4102)

## Completed
- Preserved `uv1` through `mergeDistrictParts` / indexed merges; added `ensureLightMapUVs` safety net before finish adaptation.
- Shared one `KTX2Loader` per renderer; lightmaps reuse the scans loader; atlas color prefers raster on mobile WebGPU.
- Mobile foliage: physical cutout (no SSS) + explicit `alphaTestNode`; simpler mobile lawn photoscan graph.
- Raised low-end DPR to 1.25× / presentation budget; single cascade from tier 1 on phones.
- Revision bumped to R179; change notes in `R179-CHANGES.md`.

## Verification
- Targeted unit tests for the new paths (pending full `npm test` in this run).
- Build / Clean zip pending after tests.

## Remaining
- Run `npm test` and `npm run build`; export Clean zip; open PR.
