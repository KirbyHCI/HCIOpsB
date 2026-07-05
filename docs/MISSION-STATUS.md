# HCIOpsB mission status

**Last updated:** 2026-07-05  
**Confidence to iterate:** **Yes** — Phase A base loop works; strategic features are toggled off by default via **F00**.

---

## Functional today (high confidence)

| System | Profile | Notes |
|--------|---------|-------|
| Workbench F5 + GM deploy | F00+ | PMC HQ ~1871/2850, `HOB_PlaytestHostGmComponent` |
| Gear crates + locker + QM desk | F01 | Layer-placed; crate fill needs F01 amenities flag |
| Fleet on layer + respawn | F01 | Layer vehicles + `HOB_VehicleRespawnManagerComponent` |
| Cargo trucking | F02 | Depot on layer; `HOB_CargoDeliveryManager` on runtime services |
| Local WorldSim API | F03 | `http://127.0.0.1:8795` — economy/mood/relations in JSON |
| VPS presence / sites | F04+ | Site markers + guards when presence apply ON |
| Overt / covert actors | F05–F06 | VPS seed + presence spawner |
| HVT VIP detail | F07 | `is_hvt` actors + escort spawn |
| Doors / homes | F08 | Experimental — Breachable Doors mod |
| Companies (logging/mining) | F09 | VPS `/companies` + cargo destinations |

---

## Off by default (F00 baseline)

- WorldSim HTTP (STANDALONE)
- State / presence polling
- Crate auto-fill + fleet respawn managers
- Door registry + auto-lock
- Ambient civilians (except F06)

---

## Not functional / design only

| System | Status |
|--------|--------|
| Group operations (F04 roadmap ID) | No code — design in WORLDSIM-DESIGN.md |
| Player-facing budget/morale UI | VPS only |
| Resource stockpiles | Not modeled |
| hci-factionsb patch/decal session | Incomplete; GUID duplicates may break Workbench |
| Auto-spawn on connect | Frozen Phase A |
| Custom QM NPC prefab | Use `HFB_LE_Detective_Jeans` instead |

---

## Recommended enable order

1. **F00** — Workbench load, WorldSim off  
2. **F01** — Amenities (crates, fleet, QM)  
3. **F02** — Trucking (same layer; test cargo depot)  
4. **F03** — WorldSim state poll (local API)  
5. **F04** — Faction sites (presence apply)  
6. **F05–F09** — Agents, HVTs, doors, companies  

---

## Commands

```powershell
cd E:\Workspace\HCIOpsB\scripts

# Full stack Workbench (addon testing, PMC HQ, all HCI projects)
.\Apply-WorkbenchFullStack.ps1 -ClearCache

# Feature-toggle mode (WorldSim off, enable F01-F09 one at a time)
.\Apply-WorkbenchFeatureBaseline.ps1 -ClearCache
.\Set-HCIOpsBFeatureProfile.ps1 -Profile F01

# Dedicated playtest server + join
.\Start-HCIOpsBPlaytest.ps1 -Local
```

After profile change: **close Workbench**, reopen world, F7 HCIOpsB, F5.

Config: [config/feature-profiles.json](../config/feature-profiles.json)  
Active: [config/active-feature-profile.txt](../config/active-feature-profile.txt)

---

## Blockers to watch

1. **Duplicate GUIDs in hci-factionsb** — Workbench freeze; use Vanilla Core for ops-only work.  
2. **F08 doors** — join desync history with Breachable Doors.  
3. **F04+** — requires local WorldSim or VPS + healthy factions compile.
