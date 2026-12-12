# HomeStudio R180

## Black trees on Android Mali WebGPU

R179 stopped SSS foliage and preferred raster impostor atlases (alpha survived),
but crowns stayed pitch-black on ARM Mali Gen-5. Remaining causes:

- Mobile foliage still used `MeshPhysicalNodeMaterial` with screen-space
  `reliefNormal` (`dFdx`/`dFdy`) on paper-thin impostor cards, which collapses
  lighting on tile-based Mali.
- Tree/shrub impostor meshes still cast and received the sun cascade; alpha
  cards self-shadowed into solid black silhouettes (hedges already skipped
  casting on phones). Contact-footprint decals already mark the ground.
- Scanned impostor albedo is intentionally dark (~sRGB 50); under the phone
  lighting path that crushed further toward black.

### Fix

- Mobile foliage finishes are lit `MeshStandardNodeMaterial` cutouts with
  geometry normals (no relief), a modest impostor albedo lift, and the same
  map-alpha `opacityNode` / `alphaTestNode` path.
- Finish adaptation and realistic-props turn off cast/receive shadows for
  phone alpha foliage; fewer shadow draws also cuts first-frame sync pipelines.

Public/private separation and saved apartment layouts remain unchanged.
Verification results are recorded in `qa/progress.md`.
