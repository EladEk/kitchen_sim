# Unreal Android ↔ Web App Parity Audit

Reference: kitchen-sim web (`public-view/` district + `src/` personal). Target: native UE 5.9 app in `unreal/` (`com.eladek.kitchensim`).

Status key: **Done** · **Partial** · **Missing** · **Out of scope for APK** (source docs / WebXR)

Last updated: 2026-12-30 · branch `cursor/unreal-full-parity-b27a` (on LazyLoad Hebrew font fix).

## Public district viewer (`public-view/`)

| Feature / data | Web | Unreal (before this work) | Target after this work |
|---|---|---|---|
| 8 district buildings (4102, 4101, 4093, 4092, 4103, 3461, 3471, 4091) | Done | Missing (single 4102 exterior only) | **Done** — facade shells instanced at district offsets |
| Building 4102 exteriors + site context | Done | Partial — exterior orbit only | **Done** |
| Building 4102 interiors (9 floors, traced walls/doors/stairs/lifts) | Done | Missing (stripped at export) | **Done** — storey-tagged, LOD by floor |
| ~43 apartment units + duplex 32 | Done | Missing | **Done** — destination list + walk-in |
| First-person walk with collision | Done (BVH) | Partial — home plot AABB only | **Done** — floor-aware AABB from `buildingBoxes` |
| Touch joystick / left-move right-look | Done | Partial — home walk only | **Done** — district walk |
| Elevator call + floor ride | Done | Missing | **Done** — landing teleport |
| Stair / duplex height following | Done | Missing | Partial — floor elevation snap; duplex rails in collision |
| Tour map (floor plan, pose, doors) | Done | Missing | **Partial** — floor unit list + jump (not full vector plan) |
| Apartment / floor selection + deep links | Done | Missing | **Done** — UI selection (no URL deep links) |
| Wall fading / section cutaway | Done | Missing | Partial — floor LOD hides other storeys |
| Live furniture editor (~58 kinds, 8 categories) | Done | Missing | **Done** — catalog, add/rotate/delete, device save |
| Placement rules / clearances / snap | Done | Missing | Partial — walk collision vs furniture boxes |
| Named layout shelf + JSON import/export | Done | Missing | **Partial** — per-unit device JSON (no named shelf UI yet) |
| Photo / 4K capture | Done | Missing | Missing — use OS screenshot for now |
| Named viewpoints (local) | Done | Partial — baked camera presets | Partial — district orbit + destinations |
| Solar / sky by date-time | Done | Partial — day/sunset/night presets | Partial — keep 3 presets |
| Graphics quality tiers | Done | Done — חסכוני/מאוזן/אולטרה | Done |
| WebXR VR | Done | Out of scope for APK | Out of scope |
| Document password → personal app | Done | Out of scope (no WebView) | Out of scope |

## Personal Home Studio (`src/HomeApp.jsx`)

| Feature | Web | Unreal | Target |
|---|---|---|---|
| Garden apartment + rooms walk | Done | Done — דירה וגינה | Done |
| Door / shutter open-close | Done | Done | Done |
| Kitchen deep-link from home | Done | Partial — separate scene tab | Done — scene switch |
| Room finishes / flooring schedule | Done | Missing | Missing (later) |
| Electrical / water / lighting overlays | Done | Missing (stripped at export) | Missing (later) |
| Contractor MEP overlay | Done | Missing | Missing (later) |
| Yard / shed / fence editor | Done | Missing | Missing (later) |
| Security camera planner | Done | Missing | Missing (later) |
| Sun by date/time + Israel clock | Done | Partial — 3 presets | Partial |
| Design undo/redo + named variants | Done | Missing | Missing (later) |
| Planning report / JSON import-export | Done | Missing | Missing (later) |
| HE/EN language toggle | Done | Partial — Hebrew only | Partial — Hebrew RTL kept |

## Personal Kitchen Studio (`src/KitchenApp.jsx`)

| Feature | Web | Unreal | Target |
|---|---|---|---|
| Kitchen 3D tour + kinematics | Done | Done | Done |
| Finish swatches (base/upper/stone) | Done | Done | Done |
| Under-cabinet LED + island décor toggle | Done | Done | Done |
| Plan / elevation 2D views | Done | Missing | Missing (later) |
| Electrical / water services overlay | Done | Missing | Missing (later) |
| Specs / source plans gallery | Done | Missing | Missing (later) |
| Undo/redo / variants / planning sheet | Done | Missing | Missing (later) |
| PNG/SVG/JSON export | Done | Missing | Missing (later) |

## Data pipeline

| Item | Status |
|---|---|
| `npm run unreal:assets` → kitchen / home / building | Done (pre) |
| District layout + shells + interiors + walk + destinations | **This work** → `building` scene expanded + `furniture-catalog.json` |
| Same source modules as web (`building-layout`, `building-navigation`, `district-layout`, `apartment-editing`) | **This work** — export reads them; no hand-copied geometry |
| `python3 unreal/Tools/build.py --verify` | Must stay green |
| Web `npm test` | Untouched; must stay green |

## Honest remaining gaps (after this branch)

1. **Photoreal web stack** (scanned IBL, lightmaps, WebGPU, adaptive quality) — Unreal uses its own materials/lighting; not a 1:1 visual match.
2. **Full clearance editor / snap assistants / ghost furniture** — basic placement validation only on device.
3. **Personal MEP / finishes / yard / security / planning report** — deferred after district walk + furniture.
4. **Photo capture API** — OS screenshot until a dedicated capture path is added.
5. **APK packaging** — requires UE 5.9 Windows machine (`Elad_Lab_Laptop`); not available in this cloud VM.
6. **Duplex private-stair continuous height** — collision present; smooth stair pose may need on-device tuning.

## Priority order (implementation)

1. District buildings + 4102 interiors (asset export + LOD)
2. Walking tour (collision, joystick, elevator, map, apartment select)
3. Furniture editing (catalog, CRUD, persistence)
4. Remaining personal-studio features (later increments)
