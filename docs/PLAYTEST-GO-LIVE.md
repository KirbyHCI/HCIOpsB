# Playtest go-live (minimum)

Use this checklist. Do **not** iterate custom character prefabs — they are not required for playtest.

## What you need in-game

| Need | Prefab to place | Interact |
|------|-----------------|----------|
| Issue weapons/ammo from crate | `HOB_GearIssueCrate` | Open crate inventory (~15s after join on dedicated) |
| Uniform variants | `HOB_BackRoomLocker` | Open crate inventory |
| Quartermaster requisitions | `HOB_QuartermasterDesk` | Scroll wheel on **QM glass pane** → **Open requisitions** |
| Clerk at counter (optional visual) | **`HFB_LE_Detective_Jeans`** from **hci-factionsb** | None — visual only |
| Vehicles | Any fleet prefab + `HOB_PlacedFleetVehicleComponent` | You place these |

**Do not use `HOB_QuartermasterDeskNpc` for go-live.** Place `Prefabs/Characters/Law/HFB_LE_Detective_Jeans.et` from hci-factionsb instead. Requisitions are on the glass pane, not the NPC.

## Workbench (F5 local test)

```powershell
cd E:\Workspace\HCIOpsB\Scripts
.\Apply-WorkbenchF5Lite.ps1 -F5 -ClearCache
```

1. Close Workbench if open, run script above, reopen `HOB_WorthyIslands.ent`
2. **F7** compile HCIOpsB once
3. On `default.layer` (edit terrain layer): place amenities at PMC base / armory
4. Run `.\Apply-WorkbenchF5Lite.ps1 -F5`, close/reopen world, **F5**
5. **J** → deploy HFB PMC soldier at spawn
6. Scroll wheel QM glass pane → **Open requisitions**

Success = visible arsenal boxes, visible glass pane at counter, catalog dialog opens, one item issues per request.

## Dedicated playtest (go live)

Terminal 1:

```powershell
cd E:\Workspace\HCIOpsB\Scripts
.\Start-HCIOpsBPlaytest.ps1 -Local
```

Terminal 2:

```powershell
cd E:\Workspace\HCIOpsB\Scripts
.\Join-HCIOpsBPlaytest.ps1
```

1. **J** → deploy PMC at HFB PMC Base spawn
2. Wait ~10s for log: `[HOB] BaseCrates: LAYER_PLACED` or crate provision lines
3. QM glass pane → requisitions
4. Locker crate → take uniform from inventory

Optional auto-spawn instead of GM deploy:

```powershell
.\Start-HCIOpsBPlaytest.ps1 -Local -SpawnAs GRS
```

`-SpawnAs` now injects `HOB_DirectSpawnBootstrapComponent` into the active playtest layer,
so you can test character spawn/credential flow without losing your custom HQ placements.
On connect, a join dialog now prompts you to select an existing character or create a new contractor before spawn proceeds.

## Layer-placed amenities (recommended)

Amenities must be on the layer **before** dedicated start if using `LAYER_PLACED` mode (default in LOCAL_AMENITIES).

Place on layer in Workbench edit session:

- `HOB_GearIssueCrate`
- `HOB_BackRoomLocker`
- `HOB_QuartermasterDesk`
- `HFB_LE_Detective_Jeans` (hci-factionsb) at the counter

Save layer. Do **not** save a fat cached layer on reopen if Workbench prompts — use the script layer swap instead.

## If something is invisible

Only three causes left:

1. **Stale layer entity** — delete it, place fresh prefab from browser
2. **Stale rdb cache** — `Apply-WorkbenchF5Lite.ps1 -ClearCache`, F7 again
3. **Wrong prefab** — use table above; QM desk parents vanilla `Glass_100x42`, crates use `ArsenalBox_Base`

## Out of scope for first playtest

- Custom `HOB_QuartermasterDeskNpc` mesh
- Personal stash open-inventory
- WorldSim VPS (use `-Local` for first session)
- Auto-spawn polish / possess bootstrap

Ship when: spawn → QM requisition → locker uniform → gear crate has weapons.
