# HCIOpsB Playtest Loop

This is the execution loop for early milestones while the VPS simulation stack is brought online.

## What made dedicated join work (2026-06-30)

Verified session: `logs_2026-06-30_10-47-13` (server) + `logs_2026-06-30_10-51-12` (client).

### Root cause of repeated failures

1. **Server and client did not use the same `-addons` list** — server excluded ACE Captives (69 mods); client included it (70 mods). Script CRCs diverged. Server logged `possibly unauthorized client` kick loops.
2. **Spawn-test detour made things worse** — new mission/layer prefabs not in tiny `resourceDatabase.rdb` (~7.9 KB). Wrong GUID errors on `GameMode_Plain`, custom faction manager, etc.
3. **Ambient Civilians quarantined off disk** — mod stayed in gproj deps but folder was moved; inconsistent load vs client.
4. **Deferred ambient / playtest scripts had compile errors** on first deploy (`OnGameStateChanged` name clash, `SetEnabled`, `GetOnGameStateChanged`).

### Fixes that matter

| Fix | What |
|-----|------|
| **One mod list** | `Get-HCIOpsBPlaytestMatchedModIds` — single function for server + all join scripts. **No exclusions.** ACE Captives + Ambient Civilians + Ambient Renegades stay in `-addons`. |
| **Join redeploys before launch** | `Prepare-HCIOpsBPlaytestClientJoin` copies HCIOpsB + HCIFactionsB to server addons, restores ambient mods from quarantine, returns same mod IDs. |
| **Hard assert** | `Assert-HCIOpsBPlaytestModsMatchServerLog` — join **throws** if client `-addons` ≠ server log (verified **72 IDs** on success run). |
| **Same addonsDir** | Both use `C:\Users\Kirby\Documents\My Games\ArmaReforgerServer\addons` via `Get-HCIPlaytestHostJoinPaths`. |
| **WorldSim layer (default)** | `default.layer.worldsim` → `default.layer`. Full `HOB_RuntimeGameModeServices` via deferred spawn. See `docs/WORLDSIM-GAMEMODE.md`. |
| **Join-debug layer** | `default.layer.playable` with `m_bSkipRuntimeServices 1` — use `Start-HCIOpsBPlaytest.ps1 -JoinDebug` only. |
| **Runtime services gate** | Bootstrap skips services only when `m_bSkipRuntimeServices` is set, not merely because playtest component exists. |
| **Deferred Ambient Civilians** | `HOB_DeferredAmbientCiviliansComponent` + modded `AC_CivilianManager` / `AC_VehicleManager` — AC **loaded** but zones don't start until **GAME + first player connected 30s**. |
| **No quarantine on server start** | Removed `Quarantine-HCIPlaytestAmbientMods` from `Start-HCIOpsBDedicatedServer`. |

### Commands (current path)

See also [`docs/MISSION-DEV.md`](MISSION-DEV.md).

```powershell
cd E:\Workspace\HCIOpsB\Scripts
.\Start-HCIOpsBPlaytest.ps1              # default: -Local LOCAL_AMENITIES (crates + fleet + WorldSim)
.\Start-HCIOpsBPlaytest.ps1 -JoinDebug    # emergency: GM only, no RuntimeGameModeServices
.\Start-LocalWorldSim.ps1                 # FastAPI only (127.0.0.1:8795)
.\Join-HCIOpsBPlaytest.ps1                # must print "Mod list verified: N IDs match server log"
.\Check-HCIOpsBAddonParity.ps1            # server vs client mod list check
```

### Success signals in logs

- Server: `SCR_BaseGameMode::OnGameStateChanged = GAME`
- Server: `Players connected: 1 / 1`
- Server: `[HOB] PlaytestHostGm: GAME_MASTER granted (player id=1 name=KirbyHCI)`
- Server: `[HOB] RuntimeGameModeServices: spawned deferred`
- Server: `[HOB] BaseCrates: anchor from PMC spawn`
- Server: `[HOB] VehicleRespawn: fleet` (enabled message)
- Server: `[HOB] DeferredAmbient: AC civilian/vehicle managers enabled` (≥30s after first connect)
- Client: `SCR_BaseGameMode::OnGameStateChanged = GAME`
- In-game: **J** opens Game Master — deploy PMC soldier manually at HFB PMC Base spawn point

### Spawn policy (2026-06-30)

**Frozen until Phase A green.** GM-only entry: `KirbyHCI` auto-GM ~5s after connect, deploy via **J**. Auto-spawn, possess bootstrap, and `SCR_MenuSpawnLogic` mods are **archived/removed**. See `Scripts/_archived/` and `docs/MISSION-DEV.md`.

### Still open

- **Phase A in-game validation** — see `docs/IMPLEMENTATION-STATUS.md` Phase A table
- **F7 / resourceDatabase.rdb** — run once if RuntimeGameModeServices spawn fails

## Phase A (standalone) goals

- Spawn as HFB_PMC at base
- Receive issued gear from crates/lockers
- Use Gatoma fleet with respawn behavior
- Keep all systems stable in dedicated-server sessions

## Session checklist

1. **Compile**
   - Select `HCIOpsB` addon
   - F7 compile
   - Ensure game mode has components from `docs/WORKBENCH-SETUP.md`
2. **Host**
   - Start dedicated server with `presets/mods.hci-opsb.txt`
3. **Join**
   - Connect with playtest client and verify spawn
4. **Gear**
   - Verify issued crate loadout:
     - Glock 17 + ammo
     - Chungus 870 + ammo
     - modernized Vz61 + ammo
     - RHS AR-15 + ammo
5. **Vehicles**
   - Verify stock Gatomas at base
   - Destroy one and confirm respawn
   - Leave area clear (>500m) and verify idle respawn after timer

## Phase B+ additions

When VPS worldsim is enabled:

- verify `/v1/worldsim/health` from server logs
- verify query-token auth path (`/v1/worldsim/health?t=...`) for Reforger RestApi compatibility
- verify `/v1/worldsim/economy`, `/v1/worldsim/politics`, `/v1/worldsim/companies`
- verify nearby presence spawns from API payload
- verify response activities spawn LE/EMS/PMC units and converge on incident location
- verify VIP transport/CPO behavior and concealed-vest fallback on unarmored VIPs
- verify event reports (kill/capture/raid) persist across VPS restarts
- verify dashboard (`/worldsim`) shows full simulation state

## Debug signals to log with `[HOB]`

- integration mode and API connectivity
- presence poll counts (actors/sites/events returned)
- event report ack + idempotency status
- cache fallback status during VPS outages

## Failure handling

- If VPS unavailable, continue base gameplay
- Freeze new strategic events
- Keep active ops cache and queue reports for replay
- Flush queue on reconnect
