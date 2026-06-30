# Playtest mod changes backup (2026-06-30)

Snapshot taken before **restoring** AmbientCivilians + AmbientRenegades per Kirby.

## What the agent had changed (now reverted)

| Item | Change |
|------|--------|
| `addon.gproj` (HCIOpsB) | Removed `68D8F6DC0619FF94` dependency |
| `hci-factionsb/addon.gproj` | Removed `68D8F6DC0619FF94` and `6953225C8BFB487C` |
| `presets/mods.hci-opsb.txt` | Commented out AmbientCivilians |
| `presets/mods.factionsb-compile.txt` | Commented out AmbientRenegades |
| Server addons | Moved `AmbientCivilians_*` and `AmbientRenegades_*` to `_quarantine-playtest` |
| `HCIOpsBPlaytestCommon.ps1` | Auto-called `Quarantine-HCIPlaytestAmbientMods` on server start |

## Files in this folder

- `addon.gproj` — HCIOpsB **without** AC dep (agent version)
- `hci-factionsb-addon.gproj` — HCIFactionsB **without** AC/Renegades deps (agent version)
- `mods.hci-opsb.txt`, `mods.factionsb-compile.txt` — agent preset edits
- `HCIPlaytestCommon.ps1`, `HCIOpsBPlaytestCommon.ps1` — includes quarantine helper (not auto-run after restore)

## Join hang context (for next fix — do not remove deps again)

Server froze ~303s after client connect when `[AC] Started - 48 zones`. Mission `m_bCiviliansEnabled 0` did not stop AC. Fix path should be **runtime disable** or **layer/config**, not dropping gproj deps.

## Rule going forward

**Backup here (or dated sibling folder) before any mod/preset/gproj change.**
