# HomeStudio R179

## Mobile WebGPU visuals (Android / Mali)

- District geometry merges keep `uv1` so R188 lightmaps no longer warn
  `AttributeNode: uv1 not found` or sample a constant corner UV.
- Finish adaptation invents a fallback `uv1` whenever a `lightMap` is bound to
  geometry that still lacks one.
- Tree/shrub/hedge impostors on mobile WebGPU load raster atlas color (not
  Basis/ASTC) so cutout alpha survives; foliage uses a physical alpha-tested
  material instead of SSS, which rendered as black silhouettes on Mali.
- Lawn photoscan shading on phones drops the heavy blade lattice / second map
  tap that could leave a stark white ground slab after a failed compile.

## Mobile sharpness and load

- Low-end phone DPR floor rises from 1.0× to 1.25× (stronger phones to 1.5×);
  presentation and pixel budgets follow so a 3.25 panel is less muddy at tier 1.
- Auto quality starts slightly sharper (`0.92`) while still stepping down under
  sustained load; effects stay off on low-end GPUs.
- Tier ≥1 phones use one sun cascade (was two), cutting outdoor shadow draws.
- Scans and baked lightmaps share one `KTX2Loader` / Basis worker pool per
  renderer, removing the multiple-active-loaders warning and duplicate workers.

Public/private separation and saved apartment layouts remain unchanged.
Verification results are recorded in `qa/progress.md`.
