# Unreal Android ↔ Web App Parity Audit

Reference: kitchen-sim web (`public-view/` district + `src/` personal). Target: native UE 5.9 app in `unreal/` (`com.eladek.kitchensim`).

Status key: **Done** · **Partial** · **Missing** · **Out of scope for APK** (source docs / WebXR)

Last updated: 2026-12-30 · branch `cursor/unreal-yard-cameras-stairs-b27a` (stacked on PR #33).

## Unit inventory (building 4102)

Web floor plans keep **44 floor slots** and **43 unique apartment numbers**:

| Floor | Slots | Numbers |
|---|---|---|
| Ground | 4 | 1–4 |
| 1–6 | 6 each | 5–10, 11–16, 17–22, 23–28, 29–34, 35/36/32/37/39/38 |
| 7–8 | 2 each | 40–41, 42–43 |

Duplex **32** occupies floors 5 and 6. The web directory’s `uniqueUnitCount` on floor 6 is 5 because the duplex is counted once on its entry floor. Unreal exports every floor slot, including `unit:32:6`, and `destinationStart` still lands the upper slot on floor 5.

## Public district viewer (`public-view/`)

| Feature / data | Web | Unreal now |
|---|---|---|
| 8 district buildings (4102, 4101, 4093, 4092, 4103, 3461, 3471, 4091) | Done | **Done** — facade shells at district offsets |
| Building 4102 exteriors + site context | Done | **Done** |
| Building 4102 interiors (9 floors, traced walls/doors/stairs/lifts) | Done | **Done** — storey-tagged, LOD by floor |
| 44 apartment floor slots / 43 unique numbers + duplex 32 | Done | **Done** — all slots, including duplex 32 on floor 6 |
| First-person walk with collision | Done (BVH) | **Done** — floor-aware AABB from `buildingBoxes` |
| Door open/close in the district walk | Done | **Done** — interactive `tourDoor` bake, default open, tap/list toggle, closed-leaf collision |
| Touch joystick / left-move right-look | Done | **Done** |
| Elevator call + floor ride | Done | **Done** — landing teleport |
| Stair / duplex height following | Done | **Done** — `stairPose` / `duplexPose` height, floor change at flight ends |
| Tour map (floor plan, pose, doors) | Done | **Done** — vector walls, unit polygons, door leaves, player heading |
| Apartment / floor selection + deep links | Done | **Done** — UI selection (no URL deep links) |
| Wall fading / section cutaway | Done | Partial — floor LOD hides other storeys |
| Live furniture editor (~58 kinds, 8 categories) | Done | **Done** — catalog, add/move/rotate/resize/duplicate/delete |
| Placement rules / clearances / snap | Done | **Done** — 5 cm / wall snap, overlap and wall-gap hints |
| Named layout shelf + JSON import/export | Done | **Done** — named shelf (up to 6), device save, Saved/Studio JSON |
| Photo / 4K capture | Done | **Done** — Unreal screenshot to Saved/Studio |
| Named viewpoints (local) | Done | Partial — district orbit + destinations |
| Solar / sky by date-time | Done | **Done** on kitchen/home — NOAA date + time; district keeps day/sunset/night |
| Graphics quality tiers | Done | Done |
| WebXR VR | Done | Out of scope for APK |
| Document password → personal app | Done | Out of scope (no WebView) |

## Personal Home Studio (`src/HomeApp.jsx`)

| Feature | Web | Unreal now |
|---|---|---|
| Garden apartment + rooms walk | Done | Done |
| Door / shutter open-close | Done | Done |
| Kitchen deep-link from home | Done | Done — scene switch |
| Room finishes / flooring schedule | Done | **Done** — wall and floor palettes from `HOME_FINISHES` / `FLOOR_FINISHES` |
| Electrical / water / lighting overlays | Done | **Done** — markers from `home-model` layouts |
| Contractor MEP overlay | Done | **Done** — `status: plan` / contractor points |
| Yard / shed / fence editor | Done | **Done** — shed, pergola and fence from `yard-design` limits, with the same plot/house/chamber/window/AC/exit checks |
| Security camera planner | Done | **Done** — C1/C2/C3 placement, yaw/tilt/height, NVS8 87°/44° coverage and target visibility |
| Sun by date/time + Israel clock | Done | **Done** — date/time steppers at Ofakim |
| Design undo/redo + named variants | Done | **Done** — furniture undo/redo; named personal variants |
| Planning report / JSON import-export | Done | **Done** — overlay counts, rooms, solar, furniture, yard and cameras |
| HE/EN language toggle | Done | Partial — Hebrew RTL kept |

## Personal Kitchen Studio (`src/KitchenApp.jsx`)

| Feature | Web | Unreal now |
|---|---|---|
| Kitchen 3D tour + kinematics | Done | Done |
| Finish swatches (base/upper/stone) | Done | Done |
| Under-cabinet LED + island décor toggle | Done | Done |
| Plan / elevation 2D views | Done | **Done** — cabinet plan, work-wall and fridge-wall sheets from `ROOM` / `LONG` / `SHORT` / `UPPERS` / `ISLAND` |
| Electrical / water services overlay | Done | **Done** — kitchen electrical and water markers |
| Specs / source plans gallery | Done | Missing — source drawings stay in the web package |
| Undo/redo / variants / planning sheet | Done | **Done** — named variants + planning report |
| PNG/SVG/JSON export | Done | Partial — screenshot PNG + furniture JSON |

## Data pipeline

| Item | Status |
|---|---|
| `npm run unreal:assets` → kitchen / home / building + `studio.json` | Done — geometry revision **8** |
| District layout + shells + interiors + walk + destinations + door actions + floor maps + stair rects | Done |
| Yard, camera and kitchen-sheet metadata in `studio.json` from the same web modules | Done |
| Same source modules as web | Done — export reads them; no hand-copied geometry |
| `python3 unreal/Tools/build.py --verify` | Must stay green |
| Web `npm test` | Untouched; must stay green |

## Honest remaining gaps

1. **Photoreal web stack** (scanned IBL, lightmaps, WebGPU, adaptive quality) — Unreal uses its own materials/lighting.
2. **Source-plan gallery, WebXR, document password** — stay on the web package.
3. **APK packaging** — requires a UE 5.9 Windows machine; none was connected for this run.
4. **Wall fading / named viewpoints / HE-EN toggle** — still partial; the four requested follow-up items are now in the native UI.

## Priority order (implementation)

1. District buildings + 4102 interiors
2. Walking tour (collision, joystick, elevator, map, doors, apartment select, stair height)
3. Furniture editing (catalog, CRUD, snap, layouts)
4. Personal studio features (finishes, MEP, sun, variants, report, capture, yard, cameras, kitchen sheets)
