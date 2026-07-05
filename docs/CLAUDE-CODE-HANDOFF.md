# HCIOpsB + HCIMission — Claude Code handoff

**Audience:** Claude Code (or any agent) starting cold on Kirby's Arma Reforger stack.  
**Date context:** July 2026 session — Workbench pain from HCIFactionsB asset work, need to isolate mission core.

**Full doc set:** start at [CLAUDE-DOC-INDEX.md](./CLAUDE-DOC-INDEX.md)

| Doc | Purpose |
|-----|---------|
| [CLAUDE-FEATURE-ROADMAP.md](./CLAUDE-FEATURE-ROADMAP.md) | Enable features **one at a time** (F01 trucking → F09 companies) |
| [CLAUDE-MISSION-GUIDE.md](./CLAUDE-MISSION-GUIDE.md) | Layers, bootstrap, WorldSim, playtest commands |
| [CLAUDE-PREFAB-AUTHORING.md](./CLAUDE-PREFAB-AUTHORING.md) | Workbench/ARTM prefabs — tips, pitfalls |
| [CLAUDE-HCI-ADDONS-GUIDE.md](./CLAUDE-HCI-ADDONS-GUIDE.md) | hci-factionsb, hci-patches, Register rules |

---

## 1. Three repos / folders that matter

| Path | Role |
|------|------|
| `E:\Workspace\HCIOpsB` | **Playtest mission** — Worthy Islands world, scripts, amenities, WorldSim hooks. Own git repo. |
| `E:\Workspace\HCIMission\hci-factionsb` | **Units / vehicles / factions** — HFB_PMC, LE, patches on uniforms. HCIOpsB depends on this in normal play. |
| `E:\Workspace\HCIMission\hci-patches` | Patch materials (GRS, logos). Used by factions + full ops stack. |

HCIOpsB is **not** `hci-ops` or `hci-factions` (older HCIMission addons). Kirby playtests **HCIOpsB only**.

Factions root pointer: `HCIOpsB/config/factionsb-root.path` → `../HCIMission/hci-factionsb`

---

## 2. Mission variants (same world `HOB_WorthyIslands.ent`)

| Mission | Script | Layer template | Purpose |
|---------|--------|----------------|---------|
| **25** `HOB_WorthyIslands.conf` | `Start-HCIOpsBPlaytest.ps1 -Local` | `playtest-local` | **Normal PMC HQ playtest** (~1871/2850), WorldSim on `127.0.0.1:8795` |
| **26** spawn tests | `Start-HCIOpsBSpawnTest.ps1` etc. | various | CIV/PMC spawn debugging |
| **28** `VanillaBastard.conf` | `Start-HCIOpsBVanillaBastard.ps1` | `vanilla-bastard` | FIA + vanilla vehicles; **still loads HCIFactionsB** (smaller mod list) |
| **29** `VanillaCore.conf` | `Start-HCIOpsBVanillaCore.ps1` | `vanilla-core` | **True core test — NO HCIFactionsB compile** |

Layer files live in: `HCIOpsB/Worlds/MP/HOB_WorthyIslands_Layers/default.layer.*`  
Active file for Workbench/server: `default.layer` (copied from a template by scripts — **do not hand-edit without updating the template**).

---

## 3. Commands Kirby actually uses

### Restore normal ops (after vanilla-core / F5 experiments)

```powershell
cd E:\Workspace\HCIOpsB
.\scripts\Restore-HCIOpsBPlaytest.ps1 -ClearCache
```

Sets: full `addon.gproj`, `default.layer` ← `playtest-local`, full mod stack + HCIFactionsB junction.

### Normal dedicated playtest

```powershell
.\scripts\Start-HCIOpsBPlaytest.ps1 -Local
```

Starts local WorldSim API if needed, PMC HQ layer, ~57+ workshop mods + HCIOpsB + HCIFactionsB.

### Workbench F5 on **full stack** (PMC spawn at template 1250/3168)

```powershell
.\scripts\Apply-WorkbenchF5Lite.ps1 -F5 -ClearCache
```

Uses `f5bare` layer. Close Workbench, reopen, F7 HCIOpsB, F5, **J** for GM.  
If prompted to save `default.layer` → **No**.

### Workbench F5 **without HCIFactionsB** (isolate mission scripts)

```powershell
.\scripts\Start-HCIOpsBVanillaCore.ps1 -F5
# or
.\scripts\Apply-WorkbenchVanillaCore.ps1 -F5 -ClearCache
```

Swaps `addon.gproj` to `config/addon.gproj.vanilla-core` (no factions/patches deps). FIA spawn. F7 **HCIOpsB only**.

### Vanilla bastard (FIA + WorldSim, still has factions mod)

```powershell
.\scripts\Start-HCIOpsBVanillaBastard.ps1 -F5    # Workbench
.\scripts\Start-HCIOpsBVanillaBastard.ps1 -Join   # Server + client
```

---

## 4. What likely causes Workbench / load failures

1. **`ResourceDB: duplicate GUID found` in HCIFactionsB**  
   Workbench freezes after world load (~4% or when opening world). Duplicate GUIDs in `hci-factionsb` (vehicle prefabs, `.emat.meta`, deleted emergency-light assets reusing IDs) force a full resource DB rebuild.  
   **Mitigation:** fix duplicates in HCIMission; run `-ClearCache`; or use **Vanilla Core** to bypass factions compile entirely.

2. **Wrong `default.layer` active**  
   Session left on `f5bare`, `vanilla-bastard`, or a fat cached layer. WorldSim components pointing at `127.0.0.1:8795` without API running → hang or empty sim.  
   **Mitigation:** `Restore-HCIOpsBPlaytest.ps1` or explicit `Try-WorkbenchLayer.ps1 playtest-local`.

3. **HCIOpsB always depended on HCIFactionsB in `addon.gproj`**  
   Even “vanilla” layers still compiled broken factions until mission **29 / vanilla-core** split.  
   **Mitigation:** `config/addon.gproj.vanilla-core` + `Apply-WorkbenchVanillaCore.ps1`.

4. **`HOB_RuntimeGameModeServices` placed on layer** (`default.layer.full`)  
   Known Workbench freeze. Runtime spawner in scripts is correct; layer should stay **f5bare** or **playtest-local** pattern.

5. **Mod stack drift**  
   Workbench loading 100+ addons instead of ~73. Re-run `Apply-WorkbenchF5Lite.ps1` or `Setup-Workbench.ps1` with Workbench **closed**.

6. **Stale `resourceDatabase.rdb`**  
   After GUID fixes, purge Workbench profile cache (`Apply-* -ClearCache`).

---

## 5. What DOES work (when environment matches)

- **Mission 25 + `playtest-local` + `Start-HCIOpsBPlaytest.ps1 -Local`** with WorldSim on port 8795  
- **PMC HQ coords** preserved in `default.layer.playtest-local` / `pmc-hq` (~1871/2850 — **never reset to 1250/3168**)  
- **Workbench F5** via `Apply-WorkbenchF5Lite.ps1 -F5` + `f5bare` (full stack, PMC spawn)  
- **Vanilla Core F5** via `Start-HCIOpsBVanillaCore.ps1 -F5` (no factions compile)  
- **QM / gear crate / locker** on `HOB_QuartermasterDesk`, `HOB_GearIssueCrate`, `HOB_BackRoomLocker` — use proven parents (`ArsenalBox_Base`), not experimental NPC prefabs  
- **Dedicated server join** when server log mod order matches client `-addons` (scripts assert this)

---

## 6. HCIFactionsB asset session (HCIMission) — incomplete / risky

Kirby asked for corporate logo patches, GRS transparency fixes, door decals, M923 warning light. State at handoff:

| Area | Status |
|------|--------|
| `scripts/Build-HciCorporateLogoAssets.py` | Created — generates patch/decal PNGs |
| Logo stitched / rect patches | Partially in `hci-patches` |
| Octagon + security shield decals | Prefabs/materials added; **not verified in-game** |
| Emergency warning light on M923 | **Deleted** — GUID collisions with existing emat/decal |
| Vehicle GUID fixes A511–A514 | Applied for Gatoma fleet |
| Mercura overlay `.emat.meta` | Fixed police variant GUIDs |

**Do not run** `Register-HCIFactionsB.ps1 -ForceOverwrite` unless Kirby explicitly asks — hand-tuned `.et` prefabs in Workbench are source of truth.

**Git stash marker** in HCIMission: `pre-patch-decal-backup-20260705-071750`  
**Local backups:** `E:\Workspace\Backups\HCIMission-*`, `HCIOpsB-*`

---

## 7. Rules agents must follow

- Trust Kirby's in-game reports (“not working” = verified).  
- **Vanilla assets first** — S105 = vanilla Sarka; don't cite Reloadz ref paths for hci-factionsb vehicles unless `addon.gproj` depends on Reloadz.  
- HCIOpsB prefabs: see `docs/PREFAB-RULES.md`, `docs/WORKBENCH-SETUP.md`, `docs/OPS-AGENT-ARMA-DEV-PLAYBOOK.md`.  
- No git commits unless Kirby asks.  
- Cursor ERIS relay off unless asked.

---

## 8. Key file map

```
HCIOpsB/
  addon.gproj                    ← active; full stack by default
  config/addon.gproj.full        ← canonical full deps
  config/addon.gproj.vanilla-core ← no HCIFactionsB / HCIPatches
  scripts/Restore-HCIOpsBPlaytest.ps1
  scripts/Apply-WorkbenchVanillaCore.ps1
  scripts/Start-HCIOpsBVanillaCore.ps1
  scripts/Apply-WorkbenchF5Lite.ps1
  scripts/Start-HCIOpsBPlaytest.ps1
  presets/mods.hci-opsb.txt
  presets/mods.hci-opsb-vanilla-core.txt
  presets/mods.vanilla-bastard.txt
  docs/WORKBENCH-SETUP.md

HCIMission/hci-factionsb/
  src/factionsb.manifest.json
  Scripts/Game/HFB_VehicleMatPBRBodyPaintHelper.c
  Prefabs/Characters/PMC/*.et   ← hand-maintained
```

---

## 9. Suggested next steps for takeover agent

1. Run `Restore-HCIOpsBPlaytest.ps1 -ClearCache` if Kirby wants normal PMC ops back (already scripted this session).  
2. Confirm Workbench F5 with **Vanilla Core** loads without freeze → isolates factions asset bugs from ops scripts.  
3. Grep `hci-factionsb` for remaining **duplicate GUIDs** (`ResourceManager` / `.meta` collisions).  
4. Only after core stable: resume patch/decal assets one at a time with Workbench verify after each.  
5. Optional: `HOB_FactionRegistry.c` Gatoma fallback (Sport_Black vs Base_Black) — reported not applied.

---

## 10. Ollama / local LLM in Cursor (side note)

Tunnel: `HCIMission/scripts/Start-CursorOllamaTunnel.ps1`  
Cursor: OpenAI API key = `ollama`, override base URL = cloudflare tunnel `/v1`, model `hci-coder`. Ephemeral URL each run.
