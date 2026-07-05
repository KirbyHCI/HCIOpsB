# Claude — HCI addons guide (HCIMission)

How **hci-factionsb**, **hci-patches**, and related HCIMission addons fit together — and what not to touch.

---

## Addon map

```
HCIMission/
  hci-factionsb/     GUID 9A7C4D1F3B5F6208  — units, vehicles, factions, decals
  hci-patches/       GUID C8F5A3E2B6D47910  — GRS patch prefabs + materials
  scripts/           Register, rebuild, GUID tools, logo build pipeline

HCIOpsB/             GUID 8F3C91D4A6B27E50  — mission (depends on both above)
  config/factionsb-root.path → ../HCIMission/hci-factionsb
```

**Not in workspace / legacy:** `hci-ops` (`5F2C8A1D…`) — referenced in old docs; Kirby playtests **HCIOpsB**, not hci-ops.

---

## hci-factionsb

### Purpose

Five story factions + PMC:

- `HFB_LE`, `HFB_ARMY`, `HFB_FIA`, `HFB_SYNDICATE`, `HFB_CIV`, **`HFB_PMC`**

Standalone test mission: `Missions/26_HFB_WorthyFactionsTest.conf`.

### Key files

| Path | Role |
|------|------|
| `src/factionsb.manifest.json` | Units, vehicles, factions, asset keys |
| `src/factionsb-parent-component-guids.json` | Shared character component GUIDs |
| `src/hfb-resource-guids.json` | GUID allocator registry |
| `addon.gproj` | Workshop deps (GRS, RHS, Gatoma, **HCI Patches**, etc.) |
| `Prefabs/Characters/`, `Prefabs/Vehicles/` | Many **hand-maintained** after Register |
| `Scripts/Game/HFB_VehicleDoorLogoComponent.c` | Door decal attachment |

### Dependencies (important)

- **Vanilla S105** for sedan (`{3E413771E1834FB2}Prefabs/Vehicles/Wheeled/S105/S105_base.et`) — not Reloadz Explorer UVs.
- **HCI Patches** required in gproj.
- Does **not** depend on hci-ops.

### Register workflow

```powershell
cd E:\Workspace\HCIMission\scripts
.\Register-HCIFactionsB.ps1          # NEW prefabs only — skips existing .et
.\Verify-HCIFactionsB.ps1
```

| Flag | Effect |
|------|--------|
| *(default)* | Skip existing unit/vehicle `.et` — preserves Workbench edits |
| `-ForceOverwrite` | **Wipes all unit/vehicle prefabs from manifest** — only if Kirby explicitly asks |

Always regenerated even without `-ForceOverwrite`: faction `.conf`, entity catalogs, arsenal crates.

Workbench: `Setup-HCIFactionsBWorkbench.ps1` — does **not** Register unless `-Regenerate`.

---

## hci-patches

### Purpose

Shared patch library for GRS vests, circles, tactical rects, security/badges, corporate logos.

### Key files

| Path | Role |
|------|------|
| `src/patches.manifest.json` | Patch defs + `inheritedPatches` |
| `src/parent-component-guids.json` | Required parent component map |
| `src/textures/*.png` | Source-of-truth art |
| `src/grs-patches.catalog.json` | Arsenal crate contents |
| `Materials/Patches/*.emat` | Profile-specific materials |
| `Prefabs/` | Circle, Vest, Flag, Tactical_Rect variants |

### Rebuild pipeline

```powershell
cd E:\Workspace\HCIMission\scripts
.\Rebuild-HciPatches.ps1
# = Register-HciPatchAssets + Build-HciPatchEdds + Sync-HciPatchGuids + Register-HciArsenal
```

Register **always** rewrites patch materials/prefabs from manifest (no `-ForceOverwrite` flag — manifest is source of truth).

Corporate logo generation:

```powershell
python E:\Workspace\HCIMission\scripts\Build-HciCorporateLogoAssets.py
# then Rebuild-HciPatches.ps1 + F7
```

---

## How HCIOpsB consumes addons

| Need | Source |
|------|--------|
| PMC/LE units, fleet vehicles | hci-factionsb prefabs on layer + spawn catalog |
| Patch visuals on uniforms | hci-patches materials referenced by factions loadouts / crates |
| Door octagon logo | `{9A7C4D1F00003003}` via `HFB_VehicleDoorLogoComponent` |
| Security ID item | `{B3F20A1E00000204}Prefabs/Items/Government/HCI_SECURITY_ID.et` |

`addon.gproj` lists `9A7C4D1F3B5F6208` and `C8F5A3E2B6D47910` as dependencies.

**Vanilla Core test** strips both from active gproj — see `config/addon.gproj.vanilla-core`.

---

## Recent asset work — done vs incomplete

### hci-patches (mostly in repo, needs rebuild + verify)

| Item | Status |
|------|--------|
| Logo stitched / rect stitched | Manifest + prefabs added |
| GRS transparency fixes (badge, octagon, ATS, security) | PNG/emat modified |
| Inherited GIGN/POLICE/CTSFO banner variants | In `inheritedPatches` |
| **To do** | Run `Rebuild-HciPatches.ps1`, F7, verify in Workbench + in-game on vest |

Patches appear in **GRS patch crate** via catalog — not auto-equipped on units unless manifest loadout references them (`assets.grsPatchGign` etc. often empty).

### hci-factionsb (partial / risky)

| Item | Status |
|------|--------|
| Octagon door decal | Wired in door logo component |
| Security shield decal prefab | Created — **may not be wired** in component (octagon-only revert) |
| Corporate logo decals | PNG/emat exist — need Workbench `.edds` register |
| Emergency M923 warning light | **Deleted** — had GUID collisions |
| Vehicle GUID fixes A511–A514 | Applied for fleet variants |
| Mercura overlay `.emat.meta` | Police variant GUID fixes applied |
| **To do** | `Check-LiveryDecalTextures.ps1`, duplicate GUID audit, in-game verify |

### Known breakage source

Duplicate GUIDs in hci-factionsb → Workbench `ResourceDB: duplicate GUID found` → freezes HCIOpsB Workbench even when layer uses vanilla prefabs (full gproj still compiles factions).

**Mitigation:** fix GUIDs in HCIMission; use HCIOpsB Vanilla Core for ops-only work.

---

## Pitfalls specific to HCI addons

| Pitfall | Detail |
|---------|--------|
| Reloadz naming in ref folders | `Config/Art/recon-security/.../reloadz-ref` is **not** what hci-factionsb S105 uses |
| `-ForceOverwrite` on factionsb | Destroys hand-tuned PMC/LE loadouts |
| Floating decal quads | Placeholders; real S105 livery uses BCR on mesh slot |
| Patch without `.edds` | Invisible — run edds build |
| Two Workbench projects scanning same folder | HCIOpsB-only in solution for F5 lite; factions via junction |
| Register while server running | Deploy mismatch — stop server before redeploy |

---

## Canonical prefabs (do not delete casually)

| Asset | Path |
|-------|------|
| Security ID | `{B3F20A1E00000204}Prefabs/Items/Government/HCI_SECURITY_ID.et` |
| Grey PCU + patches | `Prefabs/Characters/Uniforms/Tops/Vergy_Crye/PCU_SEC.et` |
| PMC rifleman (spawn default) | `{9A7C4D1F00000181}Prefabs/Characters/PMC/HFB_PMC_Rifleman_M4.et` |

---

## Workbench linking

Scripts mirror projects into `E:\ReforgerAddons\addons\`:

- `HCIOpsB_8F3C91D4A6B27E50`
- `HCIFactionsB_9A7C4D1F3B5F6208`
- `HCIPatches_C8F5A3E2B6D47910`

F7 order: **HCIFactionsB → HCIOpsB** (and HCIPatches if editing patches).

Vanilla Core: **HCIOpsB only**.

---

## When Kirby asks for new units/vehicles/patches

1. Decide: manifest-driven (Register) vs hand `.et` in Workbench.
2. Allocate GUIDs before creating files.
3. Parent from **proven** prefab (vanilla vehicle base or existing HFB unit).
4. Register without `-ForceOverwrite` for new entries only.
5. F7 → place/test on factions test mission or HCIOpsB layer.
6. Update entity catalog if needed for GM spawn lists.

See [CLAUDE-PREFAB-AUTHORING.md](./CLAUDE-PREFAB-AUTHORING.md) for Enfusion syntax detail.
