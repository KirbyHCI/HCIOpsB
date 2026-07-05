# HCIOpsB Mod Set (rev 9)

This addon intentionally uses a constrained workshop stack while keeping key systems needed for the long-term simulation roadmap.

## Enforcement (read this first)

You asked for **only** HCIOpsB-necessary addons. For a long time Workbench was loading **100+ mods** from the shared `E:\ReforgerAddons\addons` store because purge was optional and often skipped.

**Now fixed:** every `Apply-WorkbenchF5Lite.ps1` run calls `Setup-Workbench.ps1`, which **deletes anything not** in:

- `presets/mods.hci-opsb.txt` (mission runtime)
- `presets/mods.factionsb-compile.txt` (Workbench compile deps)
- Local junctions: HCIOpsB, HCIFactionsB, HCI Duty Shirt

See `presets/mods.never-load.txt` for mods that were incorrectly present (Reloadz, stale HCIOps, Bacon Suppressors, etc.).

**Dedicated server + join** use the same allowlist via `Get-HCIOpsBPlaytestMatchedModIds` — server and client must match.

If Workbench still feels heavy: the intentional ~73-mod stack includes full Realism Overhaul, FM Shop, Ambient Civilians, etc. For stable playtest, prefer **dedicated server** (`Start-HCIOpsBWorldSim.ps1` + `Join-HCIOpsBPlaytest.ps1`) over Workbench F5.

## Current preset file

- `presets/mods.hci-opsb.txt`

## Core decisions

- **Faction source for this remake:**
  - **HCI FactionsB** `9A7C4D1F3B5F6208` — in-repo at `hci-factionsb/`; the **only** other HCI-authored mod besides HCIOpsB
  - Do **not** load `hci-ops`, `hci-patches`, `hci-island-utilities`, or other HCIMission addons for this mission
- **Keep loaded (framework only):**
  - FM Shop `66FD0AE74CD5162D`
  - Shop System `5D2D1436D1FA5A13`
  - HTTPX `66F959D6363C774F`
- **Not player-facing in v0:** no buy/sell loop yet. Players receive issued gear from base crates.
- **Approx count:** ~64 workshop mods.
- **Workbench compile-only** (see `presets/mods.factionsb-compile.txt`): dOb, Ambient Renegades, Press Gear, Attachment Framework (+ Core), Tactical Patches, **Zeliks Character**, and local **hci-duty-shirt** junction (uniform resource IDs). Not loaded on dedicated server mission preset.

## Explicit exclusions

- Reloadz Vehicles `60CAFAA76E027A42` (not used; setup script removes if present)
- Placeable Posters `62B40182B1190ACF`
- Better Patches Pack `656539348A725215`
- CZ Scorpion `5AD6FDAC65418DEA`
- Bacon Suppressors `5AB301290317994A`
- Pegasus Vehicle Weapons `662261D103F3E8FD`
- Local HCIMission addons (greenfield HCIOpsB only)

## Why FM/Shop remain loaded

Even before player-facing economy:

- background budget simulation can later map to concrete currency flows
- interfaces and item definitions are ready for future activation
- reduces migration cost when enabling player economy in later milestones

## Validation checklist (M0)

1. Load preset and verify all workshop IDs resolve.
2. F7 compile in Workbench with `HCIOpsB` selected.
3. Confirm mission opens on Worthy Islands.
4. Confirm no dependency on `hci-ops` or `hci-island-utilities`.
