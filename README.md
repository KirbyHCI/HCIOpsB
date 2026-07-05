# HCI Operation Worthwhile

Unified Arma Reforger mission project: **HCIOpsB** (game + VPS WorldSim) and **HCIFactionsB** (factions, gear, vehicles).

| Addon | Path | Workshop GUID |
|-------|------|---------------|
| HCIOpsB | repo root (`addon.gproj`) | `8F3C91D4A6B27E50` |
| HCIFactionsB | `E:\Workspace\HCIMission\hci-factionsb` (sibling — see `config/factionsb-root.path`) | `9A7C4D1F3B5F6208` |

HCIFactionsB is a **sibling folder** (not nested in HCIOpsB) so Workbench mounts it once. Path: `config/factionsb-root.path`. If you still have `hci-factionsb/` inside this repo:

```powershell
.\scripts\Move-HCIFactionsBOutOfOpsB.ps1
```

## Current state

- Worthy Islands mission (`Missions/25_HOB_WorthyIslands.conf`)
- curated workshop preset in `presets/mods.hci-opsb.txt`
- `services/worldsim` FastAPI + SQLite (tick sim, news feed, operator dashboard)
- game-side WorldSim bridge, on-call dispatch, doors/keys, presence pipeline
- HCIFactionsB: Police/Gendarmerie/GIGN, Army, Rebels, Syndicate, EMS, HCI PMC — **no hci-factions / hci-patches runtime dependency**

## Release

- **HCI Operation Worthwhile v0.01a** — git tag `hci-operation-worthwhile-v0.01a` (see `releases/HCI-Operation-Worthwhile-v0.01a/`)

## Workbench setup

```powershell
cd E:\Workspace\HCIOpsB
.\scripts\Setup-Workbench.ps1
```

Then F7 **HCIFactionsB**, F7 **HCIOpsB**, open the mission — details in `docs/WORKBENCH-SETUP.md`.

## Build principles

- **VPS-authoritative strategic sim**: actors, org state, relations, activities, budgets, elections.
- **Game-authoritative physical truth**: kills, captures, raids, loot, player position.
- **Async HTTP bridge**: game reports outcomes and polls nearby presence/intel/state.

See `docs/WORLDSIM-DESIGN.md` for the simulation contract.
