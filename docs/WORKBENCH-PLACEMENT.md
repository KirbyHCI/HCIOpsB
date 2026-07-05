# Workbench placement — full mission stack

## Full addon stack (same as dedicated server)

Workbench must load **the same ~73 mods** as `Start-HCIOpsBWorldSim.ps1`, not a stripped set.

```powershell
cd E:\Workspace\HCIOpsB\Scripts
# Close Workbench first
.\Apply-WorkbenchF5Lite.ps1 -WorldSim
```

That:

1. Purges `E:\ReforgerAddons\addons` to `presets/mods.hci-opsb.txt` only  
2. Sets **`default.layer.worldsim`** (GameMode + spawn — **not** RuntimeGameModeServices on layer; selecting it freezes Workbench)  
3. Junctions HCIOpsB + HCIFactionsB + duty-shirt compile  

Then: open Workbench → **F7** HCIOpsB → open `Worlds/MP/HOB_WorthyIslands.ent`.

**Editor-only** (terrain, no game stack on layer — lighter open):

```powershell
.\Apply-WorkbenchF5Lite.ps1
```

Use `-WorldSim` when you need to select HFB prefabs, Gatoma, Chungus weapons, doors, etc.

---

## Mandatory minimum (do this first)

Already in repo on the layer + prefab — **no Workbench placement required** for:

| Item | Status |
|------|--------|
| GameMode + GM + spawn point | On `default.layer.worldsim` |
| `HOB_RuntimeGameModeServices` | **Deferred spawn** at runtime (edit prefab file, not layer entity) |
| Issued-gear crates (3 boxes + 4 weapons) | Prefab attributes set |
| PMC base fleet (2× uparmored Gatoma, S105, M923 transport) | Prefab attributes on `HOB_VehicleRespawnManagerComponent` |
| Door key item prefab | Door registry default |

### Your only jobs for minimum viable play

1. **Run dedicated server** (validates prefabs resolve):

   ```powershell
   .\Start-HCIOpsBWorldSim.ps1 -Standalone
   .\Join-HCIOpsBPlaytest.ps1
   ```

2. **In game:** **J** → Game Master → deploy at PMC spawn if needed.

3. **Check base @ `1250 0 3168`:**
   - 3 wooden equipment boxes with weapons (~15s after GAME)
   - 4 Gatoma trucks in a row

4. **Ammo (optional):** edit `Prefabs/Systems/HOB_RuntimeGameModeServices.et` in Resource Browser (or as text) → `HOB_BaseCrateManagerComponent` → ammo prefabs. **Do not** place/select the services entity on the world layer — Workbench hangs.

5. **Save layer** only if you moved spawn, fleet center, or crate offsets.

---

## When you place more in Workbench

Save to `Worlds/MP/HOB_WorthyIslands_Layers/default.layer.worldsim`, then redeploy:

---

## Player spawn in Workbench (PMC spawn layer)

**Placing character entities on the map** = NPCs / props. That is **not** the player spawn list.

For **join spawn**, use one of these on the layer:

| What | Workbench action |
|------|------------------|
| **Spawn location** | Place `SpawnPoint_Base` → set **Faction** (e.g. `HFB_PMC`) |
| **Which body to spawn** (current stack) | Select **GameMode** → component **HOB Direct Spawn Bootstrap** → **Character Prefab** → pick any `.et` (e.g. `HFB_PMC_Rifleman_M4`) |
| **Deploy menu loadouts** (vanilla path) | Place `LoadoutManager_Base` → **Player Loadouts** → add **SCR Faction Player Loadout** → set prefab + **Affiliated Faction**. Needs `GameMode_Plain` + F7 rebuild of `resourceDatabase.rdb` for dedicated — not reliable on tiny rdb today. |
| **GM palette only** | Entity catalog on faction conf — **J** deploy, not auto-spawn |

Edit spawn prefab in Workbench:

```powershell
cd E:\Workspace\HCIOpsB\Scripts
.\Try-WorkbenchLayer.ps1 pmc-spawn
```

Open `HOB_WorthyIslands.ent` → edit layer → GameMode → **HOB Direct Spawn Bootstrap** → change **Character Prefab** → save layer file → redeploy / restart server.

Layer file: `Worlds/MP/HOB_WorthyIslands_Layers/default.layer.pmc-spawn`

Dedicated server:

```powershell
.\Start-HCIOpsBPmcSpawn.ps1 -Join
```

```powershell
.\Start-HCIOpsBWorldSim.ps1
```

| Later | Workbench action |
|-------|------------------|
| Base buildings / walls | Place props on worldsim layer |
| Locked doors | **Automatic** via Breachable Doors + `HOB_AutoDoorLockManagerComponent` — no per-door placement |
| Move crate/fleet anchors | Move **`HOB_Spawn_PMC`** on layer and save — crates/fleet follow spawn at runtime |
| VPS live ops | `HOB_IntegrationConfigComponent` → VPS + token |

---

## Do not use for placement

- **`-F5` / f5bare** — playtest only; RuntimeGameModeServices spawns deferred, not ideal for editing managers  
- **`default.layer.edit`** — terrain only; no RuntimeGameModeServices on layer  

Use **`-WorldSim`** for placement with the full mod stack.
