#!/usr/bin/env python3
import re
import os
import collections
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


ROOT = str(resolve_factions_root())
NAME_PAT = re.compile(r'Name "\{([0-9A-Fa-f]{16})\}([^"]+)"')

guids = collections.defaultdict(list)
for dirpath, _, files in os.walk(ROOT):
    for f in files:
        if not f.endswith(".meta"):
            continue
        p = os.path.join(dirpath, f)
        with open(p, encoding="utf-8", errors="ignore") as fh:
            m = NAME_PAT.search(fh.read())
        if m:
            guids[m.group(1).upper()].append(m.group(2))

dups = {g: paths for g, paths in guids.items() if len(set(paths)) > 1}
print(f"duplicate resource GUIDs in .meta: {len(dups)}")
for g, paths in sorted(dups.items()):
    print(g)
    for p in sorted(set(paths)):
        print(f"  {p}")
