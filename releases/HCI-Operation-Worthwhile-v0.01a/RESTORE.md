# HCI Operation Worthwhile v0.01a — restore

## Git tag

```powershell
cd E:\Workspace\HCIOpsB
git fetch --tags
git checkout hci-operation-worthwhile-v0.01a
```

Or inspect without detaching:

```powershell
git show hci-operation-worthwhile-v0.01a
```

This tag captures **both** addons in one tree:

- `addon.gproj` — HCIOpsB (`8F3C91D4A6B27E50`)
- `hci-factionsb/` — HCIFactionsB (`9A7C4D1F3B5F6208`)

## Workbench

```powershell
cd E:\Workspace\HCIOpsB
.\scripts\Setup-Workbench.ps1
```

1. F7 **HCIFactionsB**, then F7 **HCIOpsB**
2. Open `Missions/25_HOB_WorthyIslands.conf`
3. Place `HOB_RuntimeGameModeServices.et` + `HFB_PMC` spawn — see `docs/WORKBENCH-SETUP.md`

## Workshop stack

```text
presets/mods.hci-opsb.txt
```

Dedicated server: same preset via your server mod list generator.

## HCIMission note

`hci-factionsb` also exists under `E:\Workspace\HCIMission\hci-factionsb` for the broader HCI stack. **This tag is the canonical v0.01a pair** — use HCIOpsB repo for Operation Worthwhile work going forward.
