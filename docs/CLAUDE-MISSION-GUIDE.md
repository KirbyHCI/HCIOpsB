# Claude — HCIOpsB mission guide

How the Worthy Islands mission is structured, how systems boot, and how to work on it safely.

---

## What this mission is

**HCI Operation Worthwhile** — persistent PMC base sandbox on **Worthy Islands** (`596CB4A0AE84C08E`).

- **Game layer:** spawn, gear, fleet, doors, cargo, presence materialization, combat truth.
- **Strategic layer (VPS/local API):** actors, sites, budgets, mood, relations, companies — `services/worldsim/`.

Bridge: `HOB_WorldSimClient` + `HOB_RestClient` (async HTTP, idempotent event reports).

---

## Mission files

| File | Role |
|------|------|
| `Missions/25_HOB_WorthyIslands.conf` | **Primary playtest** — GM mode, 16 players |
| `Missions/26_*` | Spawn test variants |
| `Missions/28_VanillaBastard.conf` | FIA + vanilla stand-ins; still loads HCIFactionsB |
| `Missions/29_VanillaCore.conf` | HCIOpsB scripts only — no factions compile |
| `Worlds/MP/HOB_WorthyIslands.ent` | SubScene → Worthy Islands parent map |
| `Worlds/MP/HOB_WorthyIslands_Layers/default.layer.*` | Layer **templates** |
| `Worlds/MP/HOB_WorthyIslands_Layers/default.layer` | **Active** layer (copied by scripts) |
| `Prefabs/Systems/HOB_RuntimeGameModeServices.et` | All runtime managers in one prefab |

---

## Layer templates (which to use)

| Template | Use when |
|----------|----------|
| `playtest-local` | **Default PMC playtest** — HQ @ 1871/2850, amenities, LOCAL_AMENITIES |
| `playtest-vps` / `worldsim` | Full VPS polling + integration experiments |
| `playtest-standalone` | Light boot, deferred services |
| `f5bare` | Workbench F5 — minimal GM + PMC spawn at 1250/3168 |
| `vanilla-core` | Workbench/server — FIA spawn, no factions deps |
| `vanilla-bastard` | FIA + WorldSim stand-ins + HCIFactionsB |
| `edit` | Terrain editor only — no GameMode |
| `playable` | Join-debug — skips runtime services |
| `full` | **Legacy — freezes Workbench** |

Swap:

```powershell
cd E:\Workspace\HCIOpsB\scripts
.\Try-WorkbenchLayer.ps1 playtest-local
# or full restore:
.\Restore-HCIOpsBPlaytest.ps1 -ClearCache
```

**Never save** a fat cached `default.layer` when Workbench prompts after reopen — discard.

---

## Bootstrap sequence (normal `-Local` playtest)

1. Server copies `playtest-local` → `default.layer`.
2. Player joins; `HOB_DeferredWorldSimRegistry` waits ~10s (join stability).
3. `SCR_BaseGameMode_HOBBootstrap` spawns `HOB_RuntimeGameModeServices` prefab.
4. `HOB_WorldSimGameModeComponent.ApplyToServicesEntity()` sets profile:
   - `LOCAL_AMENITIES`: VPS mode → `http://127.0.0.1:8795`, state poll ON, **presence apply OFF**, crates+fleet ON, doors OFF.
5. `HOB_PlaytestHostGmComponent` grants GM to `KirbyHCI`.
6. Player presses **J**, deploys at **HFB PMC Base**.

Emergency join without services: `Start-HCIOpsBPlaytest.ps1 -JoinDebug` (`playable` layer).

---

## Runtime services prefab (managers)

`Prefabs/Systems/HOB_RuntimeGameModeServices.et` bundles:

| Component | Role |
|-----------|------|
| `HOB_IntegrationConfigComponent` | WorldSim URL, poll intervals, **feature run modes** |
| `HOB_WorldSimClient` / bootstrap | Session + polling (via bootstrap component) |
| `HOB_SpawnCatalogComponent` + `HOB_FactionRegistry` | Resolve HFB/vanilla prefabs for spawns |
| `HOB_FactionRelationsComponent` | Hostility wiring between HFB factions |
| `HOB_BaseCrateManagerComponent` | Gear crates near PMC anchor |
| `HOB_VehicleRespawnManagerComponent` | Fleet respawn (idle/destroyed) |
| `HOB_CargoDeliveryManagerComponent` | Delivery jobs, unload, ambush corridor |
| `HOB_DoorRegistryComponent` / `HOB_AutoDoorLockManagerComponent` | Keys + BD integration (off in LOCAL_AMENITIES) |
| `HOB_PresenceSpawner` | Materialize VPS actors/sites (when apply enabled) |
| `HOB_ResponseManager` | LE/EMS/PMC response from WorldSim activities |
| `HOB_OnCallDispatchComponent` | Dispatch hints + site markers |
| `HOB_CharacterServicesComponent` | Roster / credentials |
| `HOB_ErisAssetRadioComponent` | ERIS inbox radio clips |

Edit attributes on the **prefab**, not scattered on layer, unless layer-specific placement (fleet coords, cargo depot).

---

## WorldSim service

| Location | URL |
|----------|-----|
| Local dev | `http://127.0.0.1:8795` — `Start-HCIOpsBPlaytest.ps1 -Local` starts venv if needed |
| VPS prod | `https://hitcorp-intl.com/v1/worldsim/*` — token via `?t=` |

Code: `services/worldsim/app/store.py` (sim tick, budgets, mood, activities, companies).  
Tests: `cd services/worldsim && python -m pytest` (6 tests).

Dashboard: `/worldsim` on hitcorp-intl.com.

---

## Playtest commands

```powershell
cd E:\Workspace\HCIOpsB\scripts

# Normal loop
.\Start-HCIOpsBPlaytest.ps1 -Local
.\Join-HCIOpsBPlaytest.ps1          # must print mod list verified

# Workbench F5 (full stack)
.\Apply-WorkbenchF5Lite.ps1 -F5 -ClearCache

# Core test without factions compile
.\Start-HCIOpsBVanillaCore.ps1 -F5

# Restore after experiments
.\Restore-HCIOpsBPlaytest.ps1 -ClearCache
```

Mod list: `presets/mods.hci-opsb.txt` (~57 workshop + HCIOpsB + HCIFactionsB + HCIPatches).

---

## Phase A — what works today

| System | Notes |
|--------|-------|
| Server/client mod parity | Join assert + ~72 IDs |
| Auto-GM for KirbyHCI | `HOB_PlaytestHostGmComponent` |
| Gear crates + fleet | LOCAL_AMENITIES profile |
| Quartermaster requisitions | `HOB_QuartermasterDesk` (glass pane) |
| Cargo depot + M923 haul | See F01 in feature roadmap |
| Local WorldSim state poll | No presence apply by default |
| Deferred ambient civilians | GAME + 30s delay |
| Player death → WorldSim report | Modded respawn component |

Record pass/fail in [IMPLEMENTATION-STATUS.md](./IMPLEMENTATION-STATUS.md) and [MISSION-DEV.md](./MISSION-DEV.md) Phase A checklist.

---

## Frozen until Phase A green

Do **not** iterate these without explicit Kirby approval:

- Auto-spawn on connect
- Client possess bootstrap
- `SCR_MenuSpawnLogic` mods
- Spawn-test archived layers
- Custom `HOB_QuartermasterDeskNpc` for go-live

---

## Editing the mission safely

1. **Terrain / prop placement:** `Apply-WorkbenchF5Lite.ps1 -WorldSim` or `-LocalHQ` for full world at PMC coords.
2. **Script changes:** F7 HCIOpsB; restart dedicated server after script edits.
3. **Layer amenities:** Edit `default.layer.playtest-local` template OR place in Workbench then copy back to template.
4. **Do not** reset HQ coords to template 1250/3168.
5. **Do not** add `HOB_RuntimeGameModeServices` to layer.

---

## Architecture diagram

```mermaid
flowchart TB
  subgraph game [Arma Reforger - HCIOpsB]
    GM[GameMode + Layer]
    RTS[HOB_RuntimeGameModeServices]
    WC[HOB_WorldSimClient]
    PS[HOB_PresenceSpawner]
    CR[HOB_CargoDeliveryManager]
    GM --> RTS
    RTS --> WC
    RTS --> PS
    RTS --> CR
  end
  subgraph vps [WorldSim API]
    API[FastAPI store.py]
    DB[(SQLite)]
    API --> DB
  end
  WC <-->|HTTP poll + events| API
```

---

## When things break

See [CLAUDE-CODE-HANDOFF.md](./CLAUDE-CODE-HANDOFF.md) § "What likely causes issues."

Most common: duplicate GUIDs in HCIFactionsB, wrong active layer, WorldSim URL without API running, stale `resourceDatabase.rdb`.

Use **Vanilla Core** (`29_VanillaCore`) to isolate mission scripts from factions asset breakage.
