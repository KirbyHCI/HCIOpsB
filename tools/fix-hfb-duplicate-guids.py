#!/usr/bin/env python3
"""Assign unique resource GUIDs to hci-factionsb _Item assets and the civ ambulance prefab."""
from __future__ import annotations

import re
from pathlib import Path


def resolve_factions_root() -> Path:
    repo = Path(__file__).resolve().parents[1]
    config = repo / "config" / "factionsb-root.path"
    if config.exists():
        rel = config.read_text(encoding="utf-8-sig").strip()
        if rel:
            candidate = (repo / rel).resolve()
            if candidate.exists():
                return candidate
    sibling_ops = repo.parent / "HCIOpsB-factionsb"
    if sibling_ops.exists():
        return sibling_ops
    sibling_mission = repo.parent / "HCIMission" / "hci-factionsb"
    if sibling_mission.exists():
        return sibling_mission
    legacy = repo / "hci-factionsb"
    if legacy.exists():
        return legacy
    raise SystemExit(f"HCIFactionsB root not found (see {config})")


ROOT = resolve_factions_root()

# old_guid -> new_guid (only the duplicate / _Item side gets the new id)
REMAP = {
    "9A7C4D1E00000100": "9A7C4D1E00000130",  # police shirt item BCR
    "9A7C4D1E00000101": "9A7C4D1E00000131",  # gendarmerie item BCR
    "9A7C4D1E00000102": "9A7C4D1E00000132",  # black plain item BCR
    "9A7C4D1E00000105": "9A7C4D1E00000133",  # ems white item BCR
    "9A7C4D1E00000106": "9A7C4D1E00000134",  # paramedic green item BCR
    "9A7C4D1E00000120": "9A7C4D1E00000135",  # police item emat
    "9A7C4D1E00000121": "9A7C4D1E00000136",  # gendarmerie item emat
    "9A7C4D1E00000122": "9A7C4D1E00000137",  # black plain item emat
    "9A7C4D1E00000126": "9A7C4D1E00000138",  # ems white item emat
    "9A7C4D1E00000127": "9A7C4D1E00000139",  # paramedic item emat
    "9A7C4D1F00000210": "9A7C4D1F00000217",  # civ ambulance (army M1025 keeps 210)
}

# Replace old with new only in paths containing these markers (avoid touching army M1025 refs)
ITEM_MARKERS = (
    "_Item_BCR.edds",
    "_Item.emat",
    "HFB_CIV_Ambulance_UAZ",
    "Vehicles_EntityCatalog_HFB_Civ.conf",
    "factionsb.manifest.json",
)

GUID_IN_BRACES = re.compile(r"\{([0-9A-Fa-f]{16})\}")


def should_rewrite(path: Path, old: str) -> bool:
    text = path.as_posix()
    if old == "9A7C4D1F00000210":
        return any(m in text for m in ITEM_MARKERS) or (
            path.name == "factionsb.manifest.json"
            and "Ambulance" in path.read_text(encoding="utf-8", errors="ignore")
        )
    return any(m in text for m in ("_Item", "Item_BCR", "Item.emat")) or path.suffix == ".meta" and "_Item" in path.name


def replace_guids_in_file(path: Path) -> bool:
    original = path.read_text(encoding="utf-8", errors="ignore")
    updated = original
    changed = False
    for old, new in REMAP.items():
        if old not in updated:
            continue
        if not should_rewrite(path, old):
            continue
        updated = updated.replace(f"{{{old}}}", f"{{{new}}}")
        updated = updated.replace(old, new)
        changed = True
    if changed and updated != original:
        path.write_text(updated, encoding="utf-8")
        print(f"updated {path.relative_to(ROOT.parent)}")
        return True
    return False


def main() -> None:
    orphan = ROOT / "Prefabs/Characters/Army/HFB_Army_SF_M81.et.meta"
    if orphan.exists():
        orphan.unlink()
        print("removed orphan HFB_Army_SF_M81.et.meta")

    touched = 0
    for path in ROOT.rglob("*"):
        if not path.is_file():
            continue
        if path.suffix not in {".meta", ".emat", ".et", ".conf", ".json", ".layer"}:
            continue
        if replace_guids_in_file(path):
            touched += 1

    # Civ ambulance resource id (army M1025 keeps 00000210)
    explicit = [
        (ROOT / "Configs/EntityCatalog/HFB_Civ/Vehicles_EntityCatalog_HFB_Civ.conf", "9A7C4D1F00000210", "9A7C4D1F00000217"),
        (ROOT / "Prefabs/Vehicles/Civ/HFB_CIV_Ambulance_UAZ.et.meta", "9A7C4D1F00000210", "9A7C4D1F00000217"),
        (ROOT / "Worlds/MP/HFB_WorthyIslands_Layers/default.layer", "9A7C4D1F00000210}Prefabs/Vehicles/Civ/HFB_CIV_Ambulance_UAZ.et", "9A7C4D1F00000217}Prefabs/Vehicles/Civ/HFB_CIV_Ambulance_UAZ.et"),
    ]
    for path, old, new in explicit:
        if not path.exists():
            continue
        text = path.read_text(encoding="utf-8", errors="ignore")
        if old in text:
            path.write_text(text.replace(old, new), encoding="utf-8")
            print(f"updated {path.relative_to(ROOT.parent)}")
            touched += 1

    manifest = ROOT / "src/factionsb.manifest.json"
    if manifest.exists():
        text = manifest.read_text(encoding="utf-8", errors="ignore")
        new_text = text.replace(
            '"key": "CIV_Ambulance_UAZ",\n      "catalogSlot": "Civ",\n      "factionKey": "HFB_CIV",\n      "parentPrefabKey": "vehicleAmbulanceUaz",\n      "prefabGuid": "9A7C4D1F00000210",',
            '"key": "CIV_Ambulance_UAZ",\n      "catalogSlot": "Civ",\n      "factionKey": "HFB_CIV",\n      "parentPrefabKey": "vehicleAmbulanceUaz",\n      "prefabGuid": "9A7C4D1F00000217",',
        )
        if new_text != text:
            manifest.write_text(new_text, encoding="utf-8")
            print(f"updated {manifest.relative_to(ROOT.parent)}")
            touched += 1

    print(f"done ({touched} files touched)")


if __name__ == "__main__":
    main()
