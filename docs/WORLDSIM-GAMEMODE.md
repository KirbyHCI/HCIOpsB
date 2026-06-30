# HCI Ops WorldSim Game Mode

Primary dedicated path for **HCI Operation Worthwhile** — full runtime managers, WorldSim API bridge (VPS), Game Master workflow, deferred ambient civilians.

## Quick start

```powershell
cd E:\Workspace\HCIOpsB\Scripts

# VPS WorldSim (live API at hitcorp-intl.com)
.\Start-HCIOpsBWorldSim.ps1

# Offline / no API polling
.\Start-HCIOpsBWorldSim.ps1 -Standalone

# Join (same 72-mod list as server)
.\Join-HCIOpsBPlaytest.ps1
```

`Start-HCIOpsBPlaytest.ps1` now delegates to WorldSim by default. Use `-JoinDebug` for the legacy join-only layer (no `HOB_RuntimeGameModeServices`).

## Layer variants

| File | Use |
|------|-----|
| `default.layer.playtest-standalone` | **Default playtest** — light boot, WorldSim services after join |
| `default.layer.playtest-vps` | Same, VPS API polling after join |
| `default.layer.playable` | Join-debug only (`m_bSkipRuntimeServices 1`, no WorldSim ever) |
| `default.layer.f5bare` | Workbench F5 — services spawn with prefab STANDALONE default |

Deploy copies one variant → `default.layer` before server start.

## Runtime stack

1. **GameMode** (`GameMode_Editor_Full`) on layer with:
   - `HOB_WorldSimGameModeComponent` — enables deferred services + sets integration mode
   - `HOB_DeferredAmbientCiviliansComponent` — AC civ/veh after GAME + 30s post-join
   - `HOB_PlaytestHostGmComponent` / `HOB_PlaytestPlayerSpawnComponent` — GM open, no auto-possess

2. **On layer** — `GenericEntity HOB_RuntimeGameModeServices1` on `default.layer.worldsim` (VPS) / `worldsim-standalone`. Dedicated server loads it directly — no script spawn required.

3. **Deferred spawn (F5 only)** — `default.layer.f5bare` has no services entity; `HOB_RuntimeGameModeServicesSpawner` creates it ~1.5s after F5 so Workbench does not hang on world open.

4. **Prefab** `Prefabs/Systems/HOB_RuntimeGameModeServices.et` contains:
   - `HOB_IntegrationConfigComponent`
   - `HOB_SpawnCatalogComponent`
   - `HOB_FactionRelationsComponent`
   - `HOB_DoorRegistryComponent`
   - `HOB_OnCallDispatchComponent`
   - `HOB_PlaytestBootstrapComponent` (starts VPS client when mode = VPS)
   - `HOB_BaseCrateManagerComponent`
   - `HOB_VehicleRespawnManagerComponent`

Integration mode on the spawned entity is copied from `HOB_WorldSimGameModeComponent` on the GameMode.

## Log checklist (server `console.log`)

After join and GAME state:

```
[HOB] WorldSimGameMode: active (integration=VPS, services spawn deferred)
[HOB] RuntimeGameModeServices: spawned deferred (F5-safe layer)
[HOB] RuntimeGameModeServices: integration mode = VPS (from WorldSimGameMode)
[HOB] Bootstrap: VPS worldsim client started
[HOB] DeferredAmbient: enabled N civilian + M vehicle AC managers (renegades stripped)
```

**Must NOT appear** (unless `-JoinDebug`):

```
[HOB] Playtest: skipping deferred RuntimeGameModeServices
```

## resourceDatabase.rdb

Dedicated server needs a compiled `resourceDatabase.rdb` for prefab GUID `{8F3C91D400000122}`.

1. Workbench → HCIOpsB → **F7** compile once.
2. Confirm `E:\Workspace\HCIOpsB\resourceDatabase.rdb` exists (or Workbench profile copy on deploy).

Deploy script auto-copies from repo or Workbench profile when >10 KB.

## Workbench

```powershell
.\scripts\Try-WorkbenchLayer.ps1 worldsim
# or worldsim-standalone, f5bare for F5-only
```

Close Workbench, reopen `HOB_WorthyIslands.ent`, F7, F5.

## Mission

Full mission: `{8F3C91D400000003}Missions/25_HOB_WorthyIslands.conf`

## Mod stack

Server and client use **identical** 72-mod `-addons` from `presets/mods.hci-opsb.txt`. ACE Captives + Ambient Civilians/Renegades stay loaded; civilian startup is deferred in script.

## Debug / VPS bridge tracing

When `HOB_RuntimeGameModeServices` is active, `HOB_IntegrationConfigComponent` controls bridge diagnostics:

| Attribute | Default | Purpose |
|-----------|---------|---------|
| `m_bWorldSimDebugVerbose` | on | Per-request REST logs, presence/spawn detail |
| `m_bWorldSimFileTrace` | on | Append to profile trace file |
| `m_iWorldSimDebugSummarySec` | 30 | Periodic rollup line |

**Console tags:** `[HOB][WorldSim:rest|presence|spawn|response|health|stall|summary|lifecycle|pump|defer|event]`

**Profile trace (survives crashes):**

```
Documents\My Games\ArmaReforgerServer-HCIOpsB\HOB_WorldSim\trace.log
```

**What to look for when diagnosing freezes:**

- `[WorldSim:stall]` — REST callback hung >15s (VPS or main-thread block)
- `[WorldSim:pump] TickResponsePump slow` — presence apply/spawn work blocking the frame
- `[WorldSim:spawn] heavy tick` — entity materialization taking >500ms
- `[WorldSim:summary]` — rolling counters: `rest_ok`, `err`, `timeout`, `drop`, `queue_peak`, `parse_fail`, `last_ok`
- `[WorldSim:health] healthy=false` — consecutive REST failures (degraded mode)

Tokens are stripped from logged URLs (`?t=***`).

## Next implementation work

- Wire `HOB_OnCallDispatchComponent` to live ops from WorldSim state API
- Door registry + breach actions on site prefabs
- Base crate / Gatoma fleet tuning in Workbench or layer anchors
- Presence spawner + entity tracker against VPS presence poll
- User actions (`HOB_WorldSimOpsActions`) on interactables

See also: `docs/WORKBENCH-SETUP.md`, `docs/PLAYTEST-LOOP.md`.
