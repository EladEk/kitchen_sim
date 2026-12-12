# Progress checkpoint

## Released commit
- Branch: `cursor/apt4-contractor-mep-plans-12ac`
- Work: Apartment 4 contractor electrical + plumbing/AC-drainage plan sync

## Completed
- Stored contractor plan photos under `public/house/contractor-plans/` with provenance.
- Added `src/contractor-mep.mjs` with plan-derived electrical, lighting, plumbing/drainage points and a documented plan-vs-photo discrepancy list.
- Merged plan points into `ELECTRICAL_LAYOUT`, `WATER_LAYOUT`, and `LIGHTING_LAYOUT` (`status:'plan'`, toggle `showContractorMep`).
- Wired sources gallery, HomePlan dashed markers, inspectors/facts UI, and drain/stack 3D glyphs.
- Replaced temporary simulator lamps with contractor-plan fixtures for previously undocumented rooms.

## Verification
- Targeted MEP/electrical/lighting/kitchen tests: pass (53/53).
- Full `npm test` / Clean export: pending after this commit.

## Remaining
- Run full `npm test` and `scripts/export-clean-source.mjs`.
- Open PR with discrepancy report.
