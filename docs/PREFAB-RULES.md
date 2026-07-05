# HCIOpsB prefab rules (Workbench)

Blue icon / grey thumbnail / wireframe gizmo = prefab is broken. Follow these rules **before** adding gameplay components.

## Proven patterns in this addon

| Pattern | Parent | Child adds | Example |
|---------|--------|------------|---------|
| **A — prop + script** | `ArsenalBox_Base` | `ID "HEX"` (matches `.meta`) + one `HOB_*` component | `HOB_PrefabCanary_Crate` |
| **B — radio + script** | `RadioSmall_01_black` | `ID "HEX"` + one `HOB_*` component | `HOB_DeskCommsRadio` |
| **C — glass + actions** | `Glass_100x42` (vanilla window pane) | `ID "HEX"` + one new `ActionsManagerComponent` (parent has none) | `HOB_QuartermasterDesk` |
| **D — character NPC** | `HFB_LE_Detective_Jeans` (hci-factionsb) | `ID "HEX"` + editable name/faction only | `HOB_QuartermasterDeskNpc` |

Reference: hci-ops `HO_CivilianClothing_Showcase.et`, `HO_CyberShowcaseCharacter.et` — **all HCIOpsB/hci-ops prefabs use root `ID "HEX"` matching `.meta`**, including characters.

## Do not use as parents

| Parent | Why |
|--------|-----|
| `HOB_SiteMarker` | No mesh (invisible on purpose) |
| Inventory gadgets (`PaperMap_*`, phones, keys) | Item physics — clips or vanishes |
| Bare vanilla `Character_CIV_EO_CottonShirt_1` from HCIOpsB | EO needs full loadout chain; use `HFB_LE_Detective_Jeans` instead |
| `Character_*_Randomized` | Needs runtime randomization — often invisible when layer-placed |

## Hard rules

1. **Every `.et` needs a matching `.et.meta`** (`Name "{GUID}Prefabs/..."` in meta).
2. **UTF-8 without BOM.** PowerShell `Set-Content -Encoding utf8` adds BOM → empty shell, zero components.
3. **Root `ID "HEX"` without braces**, matching `.meta` GUID — **all prefab types** (props and characters). Never `ID "{HEX}"`. Never copy the parent's internal entity ID.
4. **Characters:** parent a **complete hci-factionsb character** (loadout already wired). Override editable name/faction only. **No** `ActionsManagerComponent` on characters. **No** custom `HOB_*` script components on visual NPC prefabs.
5. **Props with scroll-wheel actions:** use a parent **without** its own `ActionsManagerComponent` (e.g. `Glass_100x42`), or **override** the parent's manager GUID with `additionalActions` only — never add a second manager with a new GUID. Do not parent `EquipmentBoxWooden` or `RadioSmall_01_black` and add a new manager (both already have one → broken template).
6. **F7 compile**, then **delete stale layer instances** and place fresh prefabs. If thumbnails stay grey after a fix, run `Apply-WorkbenchF5Lite.ps1 -ClearCache`.

## Canary prefabs (validate before amenities)

| Prefab | Tests |
|--------|-------|
| `Prefabs/Debug/HOB_PrefabCanary_Crate.et` | Pattern A — visible arsenal box |
| `Prefabs/Debug/HOB_PrefabCanary_Radio.et` | Pattern B — visible desk radio |
| `Prefabs/Debug/HOB_PrefabCanary_RadioAction.et` | Pattern C — radio + scroll wheel action |
| `Prefabs/Debug/HOB_PrefabCanary_Civ.et` | Pattern D — visible civ body (thumbnail must not be grey) |

## Quartermaster

| Prefab | Role |
|--------|------|
| `HOB_QuartermasterDeskNpc` | Visual clerk at counter — **no** scroll wheel |
| `HOB_QuartermasterDesk` | Glass service window — **Open requisitions** |
| `HOB_CargoDepot` | Layer-placed cargo pickup — park M923 nearby → **Load cargo** |

Place both at the counter. Interact with the **glass pane**, not the NPC body.

## Cargo depot (M923 logistics)

| Prefab | Role |
|--------|------|
| `HOB_CargoDepot` | Arsenal box + **Load cargo** when an M923 is parked within ~18 m |
| `HOB_CargoDepot_Container` | Red 20ft container as the load point (same logic, larger radius) |
| `HOB_M923_ContainerHaul` | Alternative M923 pre-loaded with a container — **entering the cab** auto-assigns a long-haul job to the farthest friendly base |

**Depot flow** (`HOB_CargoDepot` / `HOB_CargoDepot_Container`): spawns loader civ NPCs; park an **empty** M923 nearby → **Load cargo** → truck swaps to canvas logistics rear + supply stack, gets a WorldSim-friendly delivery marker (or Worthy static fallback).

**Container-haul flow** (`HOB_M923_ContainerHaul`): truck already carries a shipping container (child prop). `HOB_M923ContainerHaulComponent` polls the pilot seat; when a **player** boards, it enables logistics mode and calls `HOB_CargoDeliveryResolver.ResolveFarthest` → registers a delivery to the **farthest** eligible friendly base/outpost (min 2500 m). One-shot per spawned truck.

Requires **HCIFactionsB** (M923 logistics helper + base M923 prefab) in the mod stack. F7 **HCIOpsB** after adding scripts/prefabs.

## Reference: working prop prefab

```
GenericEntity : "{54986385A6AF77B2}Prefabs/Props/Military/Arsenal/ArsenalBoxes/ArsenalBox_Base.et" {
 ID "8F3C91D400000620"
 components {
  HOB_PrefabCanaryComponent "{8F3C91D400000621}" {
   m_sLabel "crate"
  }
 }
}
```

## Reference: working character prefab

```
SCR_ChimeraCharacter : "{9A7C4D1F00000151}Prefabs/Characters/Law/HFB_LE_Detective_Jeans.et" {
 ID "8F3C91D400000510"
 components {
  SCR_EditableCharacterComponent "{520EA1D2F659C85C}" {
   m_UIInfo SCR_EditableEntityUIInfo "{5298E609432D192D}" {
    Name "Quartermaster clerk (visual)"
    m_sFaction "HFB_CIV"
   }
  }
 }
}
```
