# Claude — prefab authoring (Workbench / ARTM)

How to create and edit Enfusion prefabs in this stack without breaking Workbench or grey thumbnails.

---

## Two addon families

| Addon | GUID prefix | Root ID on `.et` | Primary workflow |
|-------|-------------|------------------|------------------|
| **HCIOpsB** | `8F3C91D4` | Yes — `ID "8F3C91D4…"` matches `.meta` | Hand-author `.et` + F7 |
| **hci-factionsb** | `9A7C4D1F` | Yes | Manifest + `Register-HCIFactionsB.ps1` (skips existing units) |
| **hci-patches** | `C8F5A3E2` / band `A001/A002/A003` | Yes | `patches.manifest.json` + `Rebuild-HciPatches.ps1` |

HCIOpsB **characters for visuals** should parent **hci-factionsb** prefabs, not bare vanilla EO.

---

## Workbench workflow (every change)

1. Close Reforger client/server if deploying playtest.
2. Edit `.et` / `.emat` / PNG source.
3. **F7** the owning project (HCIOpsB and/or HCIFactionsB).
4. For new textures in factionsb decals: Workbench **Register Resource** on PNG → `.edds` (no automated edds for decal folder).
5. For hci-patches: run `.\scripts\Build-HciPatchEdds.ps1` or full `Rebuild-HciPatches.ps1`.
6. Delete stale layer instances; place fresh prefab from browser.
7. If thumbnails stay grey: `Apply-WorkbenchF5Lite.ps1 -ClearCache` (or Vanilla Core equivalent).

**Never** place `HOB_RuntimeGameModeServices.et` on `default.layer` — it spawns at runtime and placing it freezes Workbench.

---

## HCIOpsB prefab patterns (proven)

From [PREFAB-RULES.md](./PREFAB-RULES.md):

| Pattern | Parent | Child adds | Example |
|---------|--------|------------|---------|
| **A — prop + script** | `ArsenalBox_Base` | Root `ID` + one `HOB_*` component | `HOB_GearIssueCrate`, `HOB_CargoDepot` |
| **B — radio + script** | `RadioSmall_01_black` | Root `ID` + one `HOB_*` | `HOB_DeskCommsRadio` |
| **C — glass + actions** | `Glass_100x42` | Root `ID` + **one** `ActionsManagerComponent` | `HOB_QuartermasterDesk` |
| **D — visual NPC** | `HFB_LE_Detective_Jeans` | Root `ID` + editable name/faction only | Place factionsb prefab directly; skip custom `HOB_QuartermasterDeskNpc` for go-live |

### Reference prop (copy this shape)

```text
GenericEntity : "{54986385A6AF77B2}Prefabs/Props/Military/Arsenal/ArsenalBoxes/ArsenalBox_Base.et" {
 ID "8F3C91D400000620"
 components {
  HOB_PlacedGearCrateComponent "{8F3C91D400000504}" {
  }
 }
}
```

### Reference character child (minimal override)

```text
SCR_ChimeraCharacter : "{9A7C4D1F00000151}Prefabs/Characters/Law/HFB_LE_Detective_Jeans.et" {
 ID "8F3C91D400000510"
 components {
  SCR_EditableCharacterComponent "{520EA1D2F659C85C}" {
   m_UIInfo SCR_EditableEntityUIInfo "{5298E609432D192D}" {
    Name "Clerk (visual only)"
   }
  }
 }
}
```

---

## GUID and `.meta` rules

1. **16 hex digits** — never 15-digit suffixes.
2. **Root `.et` `ID`** = GUID in `.meta` `Name "{GUID}Prefabs/…"` — **no braces** in `ID` line.
3. **Never steal** a parent prefab's internal entity ID for your child root.
4. **Override existing component** → reuse parent's component instance GUID; change fields only.
5. **Add new component type** → allocate new GUID (`HfbResourceGuid.ps1 -New` for factionsb).
6. **Catalog bands** `000002xx` / `000006xx` — reserved for entity catalogs, not new resources.
7. Run `.\scripts\HfbResourceGuid.ps1 -Validate` before F7 factionsb.

Duplicate GUID → `ResourceDB: duplicate GUID found` → Workbench freeze after world load.

---

## Pitfalls (learned the hard way)

| Mistake | Symptom | Fix |
|---------|---------|-----|
| Second `ActionsManagerComponent` on character | Grey thumbnail, wireframe, no mesh | Remove manager; interact via separate prop |
| Bare `Character_CIV_EO_CottonShirt_1` parent | Empty body | Parent complete `HFB_LE_Detective_Jeans` |
| UTF-8 BOM in `.et` | Empty prefab shell | Save UTF-8 **without** BOM |
| `EquipmentBoxWooden` + new action manager | Broken merge | Use `ArsenalBox_Base` or override parent's manager GUID |
| `HOB_SiteMarker` as parent | Invisible (intentional) | Use visible prop parent |
| Wrong vehicle UV / Reloadz BCR on S105 | Misaligned livery | Read **vanilla** `S105_base.et` material slots |
| Register `-ForceOverwrite` on factionsb | Wipes Workbench loadout tweaks | Default Register skips existing `.et` |
| F7 without clearing stale layer entities | Old broken instance still in world | Delete entity, place fresh |

---

## hci-factionsb unit/vehicle prefabs

1. Edit `hci-factionsb/src/factionsb.manifest.json` (parent keys, loadout, `doorLogos`, vehicle options).
2. `.\scripts\Register-HCIFactionsB.ps1` — creates **missing** prefabs only.
3. Hand-tweak in Workbench → **do not** re-Register with `-ForceOverwrite`.
4. F7 HCIFactionsB.

Vehicle door logos: `HFB_VehicleDoorLogoComponent` on vehicle prefab; decal prefab `{9A7C4D1F00003003}` octagon. Security shield decal exists but component may still be octagon-only — verify script before wiring.

Decals: floating quads in `Prefabs/Decals/` are placeholders; proper S105 livery uses mesh decal BCR slots. Run `Check-LiveryDecalTextures.ps1` — PNG without `.edds` = invisible.

---

## hci-patches

1. PNG in `hci-patches/src/textures/`.
2. Entry in `patches.manifest.json` (parent patch prefab, material profile, GUIDs).
3. `.\scripts\Rebuild-HciPatches.ps1` (Register + edds + GUID sync + arsenal catalog).
4. F7 HCIPatches.

Corporate logos: `HCIMission/scripts/Build-HciCorporateLogoAssets.py` generates stitched/rect variants and fixes transparency on GRS patches.

Inherited patches (GIGN circle, tactical rect) live in manifest `inheritedPatches` — regenerated from source materials.

---

## Layer placement vs runtime spawn

| Entity | Where to place |
|--------|----------------|
| PMC spawn, fleet, crates, QM desk, cargo depot | On `default.layer.playtest-local` (or pmc-hq backup) |
| `HOB_RuntimeGameModeServices` | **Never on layer** — spawned ~1.5–10s after GAME |
| WorldSim-driven actors/sites | Spawned by `HOB_PresenceSpawner` when presence apply enabled |
| Debug canaries | `Prefabs/Debug/HOB_PrefabCanary_*.et` — validate before amenities |

Coords: PMC HQ **~1871, 2850**. Template spawn at 1250/3168 is for F5 bare / vanilla tests only.

---

## Validation checklist (after prefab edit)

1. F7 compile — zero script errors.
2. Prefab browser thumbnail **not grey**.
3. Place one instance on layer → visible in Workbench viewport.
4. F5 → entity visible in play mode.
5. If multiplayer test needed: dedicated server + join with mod parity assert.

---

## Tools

| Script | Use |
|--------|-----|
| `Extract-VanillaPrefabComponent.ps1` | Pull component GUIDs from vanilla parent |
| `HfbResourceGuid.ps1 -New / -Validate` | Allocate/check factionsb GUIDs |
| `Check-LiveryDecalTextures.ps1` | Find decal PNGs missing `.edds` |
| `Rebuild-HciPatches.ps1` | Full patch pipeline |
| `Register-HCIFactionsB.ps1` | New units/vehicles only (no `-ForceOverwrite`) |
| `Apply-WorkbenchF5Lite.ps1 -F5 -ClearCache` | Workbench prep full stack |
| `Start-HCIOpsBVanillaCore.ps1 -F5` | Workbench without factions compile |
