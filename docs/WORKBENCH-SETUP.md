# HCI Operation Worthwhile — Workbench Setup (M1-M3)

Use this as the exact layer setup sequence before playtesting.

## 0) Mission and world shell now in repo

- Mission header: `Missions/25_HOB_WorthyIslands.conf`
- World sub-scene: `Worlds/MP/HOB_WorthyIslands.ent`
- Runtime services prefab: `Prefabs/Systems/HOB_RuntimeGameModeServices.et` (bare `GenericEntity`, no vanilla parent — avoids Workbench freeze on open)
- Factions addon: `../HCIOpsB-factionsb/addon.gproj` (sibling folder — see `config/factionsb-root.path`)

If `hci-factionsb/` still exists **inside** this repo, run once:

```powershell
.\scripts\Move-HCIFactionsBOutOfOpsB.ps1
```

Purges non-mission addons from `E:\ReforgerAddons\addons`, links **HCIOpsB** + **HCIFactionsB** + compile-only **hci-duty-shirt**, verifies workshop mods. Reloadz is explicitly removed if present.

If Workbench still asks for **Reloadz** (`60CAFAA76E027A42`), close any stale **hci-factions** / **hci-ops** projects in the Workbench solution — Operation Worthwhile does not use that mod.

Open `Worlds/MP/HOB_WorthyIslands.ent` in Workbench.

**Prefab authoring:** see `docs/PREFAB-RULES.md` and canaries under `Prefabs/Debug/HOB_PrefabCanary_*.et` before editing amenities.

**Placement with full mission mod stack:**

```powershell
.\scripts\Apply-WorkbenchF5Lite.ps1 -WorldSim
```

Same ~73 mods as dedicated server. See `docs/WORKBENCH-PLACEMENT.md` for mandatory minimum vs later placement.

**World editor open (terrain only — lighter):**

```powershell
cd E:\Workspace\HCIOpsB
.\scripts\Apply-WorkbenchF5Lite.ps1
```

**Every run purges** `E:\ReforgerAddons\addons` to `presets/mods.hci-opsb.txt` only (~73 folders). Workbench must be closed first.

Uses **`default.layer.edit`** (terrain only — no GameMode on layer). Worthy Islands still takes ~12s to load; the editor should become interactive shortly after. Log ends at `ObjectsHeightMap::Build` — that is normal, not a hang.

**F5 playtest (swap layer first):**

```powershell
.\scripts\Apply-WorkbenchF5Lite.ps1 -F5
```

Close Workbench, reopen `HOB_WorthyIslands.ent`, then F5. Uses **`default.layer.f5bare`** (GameMode + AI + perception + PMC spawn). `HOB_RuntimeGameModeServices` spawns **at runtime** (~1.5s after F5) via script — do **not** place it on the layer.

If Workbench asks to save `default.layer` after reopening with a fat cached copy → **No** (discard).

Legacy `default.layer.full` (EnvProbe + runtime prefab on layer) is kept for reference only — it can freeze Workbench around 4%.

`CrashReports.log` entry **"CANCELED by user"** means Workbench was force-closed after a hang — not an engine crash report.

If the world **finishes loading (~12s) then freezes immediately**, check the log for `ResourceDB: duplicate GUID found` — hci-factionsb had 12 colliding resource IDs (fixed in repo). After pulling fixes, run `Apply-WorkbenchF5Lite.ps1 -ClearCache` so Workbench rebuilds `resourceDatabase.rdb` from scratch (first reopen takes longer, then should become interactive).

## 1) Add game mode components

On your scenario game mode entity, add:

- `HOB_IntegrationConfigComponent`
- `HOB_SpawnCatalogComponent`
- `HOB_PlaytestBootstrapComponent`
- `HOB_FactionRelationsComponent`
- `HOB_DoorRegistryComponent`
- `HOB_AutoDoorLockManagerComponent`
- `HOB_BaseCrateManagerComponent`
- `HOB_VehicleRespawnManagerComponent`

`HOB_AutoSpawnLogic` is a `modded` extension of `SCR_AutoSpawnLogic`, so it applies automatically once scripts compile.

## 2) Configure integration mode

In `HOB_IntegrationConfigComponent`:

- `m_eMode`: `STANDALONE` for offline playtests, `VPS` for live worldsim API
- `m_sWorldSimBaseUrl`: `https://hitcorp-intl.com`
- `m_sTokenOverride`: set only when server-side env token cannot be injected another way

## 3) Configure issued gear crates

In `HOB_BaseCrateManagerComponent`:

- `Crate/locker prefab #1..#3`: set to your chosen crate/locker prefabs
- `Base center` and offsets: set to your PMC base area
- Set `Base center` to `1250 0 3168` (default repo coordinate)
- Keep offsets at `6 0 2`, `9 0 -1`, `12 0 3` unless you need tighter spacing
- Assign these item prefabs in the component:
  - Glock 17 + ammo
  - Chungus M870 + ammo
  - Modernized Vz61 + ammo
  - RHS AR-15 + ammo

Recommended content in those crates/lockers:

- Glock 17 + ammo
- Chungus M870 + ammo
- Modernized Vz61 + ammo
- RHS AR-15 + ammo

## 4) Configure PMC base fleet respawn

In `HOB_VehicleRespawnManagerComponent` (defaults on `HOB_RuntimeGameModeServices`):

| Slot | Vehicle | HFB prefab |
|------|---------|------------|
| 1–2 | Black uparmored Gatoma (door armor, armored glass, HCI door logos) | `HFB_PMC_Gatoma_Sport_Uparmored` |
| 3 | Black S105 (armored glass, HCI door logos) | `HFB_PMC_S105_Uparmored` |
| 4 | Black M923 transport (armored glass, HCI door logos) | `HFB_PMC_M923_Transport_Uparmored` |

All four are in `hci-factionsb` → `HFB_PMC` vehicle catalog. No police lightbars on PMC fleet vehicles.

- `Fleet center`: `1250 0 3168` (or anchor to PMC spawn)
- `Vehicle count`: 4
- `Idle radius meters`: 500
- `Idle respawn delay seconds`: 3600

Behavior:

- Missing/destroyed vehicles respawn on manager checks.
- If no player is within 500m of fleet center for >1 hour, the fleet is recycled and respawned.

## 5) Compile + run

1. F7 compile.
2. Start dedicated with `presets/mods.hci-opsb.txt`.
3. Join and validate spawn, crates, and fleet behavior.

## 6) Spawn point and layer anchors (required)

- Add one `SCR_SpawnPoint` for `HFB_PMC` inside the PMC base.
- Recommended spawn anchor: `1242 0 3176` with yaw toward base interior.
- Keep all crate/fleet anchors within ~30m of the spawn point to ensure early-session access.
- Vehicle door logos do not require HCI patches.

## 7) Doors + keys (automatic — Breachable Doors)

**No manual per-door placement.** Breachable Doors (`646B350F36C6D3E4`) already hooks existing map doors.

`HOB_AutoDoorLockManagerComponent` on `HOB_RuntimeGameModeServices` sets lock policy:

| Building type | Default lock chance |
|---------------|---------------------|
| Residential / private homes | 92% |
| Commercial / offices / hideouts | 58% |
| Public / industrial | 18% |
| Gates / fences | 5% |
| Unknown (defaults residential-ish) | 85% |

Keys are assigned automatically:

- WorldSim actors with `home_site_id` receive the key for doors nearest their site.
- Site guards spawned at offices/hideouts receive the site key.
- Actors without `home_site_id` get the nearest door-cluster key at spawn position.

Optional legacy overrides: `HOB_DoorRegistryComponent` Door A–D slots still work if you need a hand-placed exception.

`m_rDoorKeyItemPrefab` can stay `Prefabs/Items/HOB_DoorKey.et`; BD keys use `Key_Base.et` automatically when a Breachable lock id is assigned.
