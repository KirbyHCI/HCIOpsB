# Mission dev — HCIOpsB baseline (2026-06-30)

Use this doc until the proper spawn/join/player epic is funded.

## Default loop

```powershell
cd E:\Workspace\HCIOpsB\Scripts
.\Start-HCIOpsBPlaytest.ps1          # -Local LOCAL_AMENITIES (default)
.\Join-HCIOpsBPlaytest.ps1           # must print "Mod list verified: 72 IDs match server log"
```

**In-game:** wait ~5s for GM grant → **J** → deploy PMC soldier at **HFB PMC Base**.

**Emergency fallback (no runtime services):**

```powershell
.\Start-HCIOpsBPlaytest.ps1 -JoinDebug
```

## What works

| System | Status |
|--------|--------|
| 72-mod server/client parity | Verified via join assert + `Check-HCIOpsBAddonParity.ps1` |
| Kirby auto-GM | `HOB_PlaytestHostGmComponent` → `[HOB] PlaytestHostGm: GAME_MASTER granted` |
| Editor GM deploy | Manual via **J** at PMC spawn point |
| Client join (no VME crash) | Respawn OnInit guard in `SCR_RespawnSystemComponent_HOBWorldSim.c` |
| RuntimeGameModeServices | Deferred ~10s after first connect on `-Local` |
| Crates + fleet | Enabled via `LOCAL_AMENITIES` profile on `default.layer.playtest-local` |
| Local WorldSim API | `http://127.0.0.1:8795` — state poll only, no presence apply |
| Deferred Ambient Civilians | GAME + 30s after first player |

## Frozen (do not iterate until Phase A green)

- Auto-spawn on connect
- Client possess bootstrap
- `SCR_MenuSpawnLogic` mods
- Spawn-test layer (`_archived/default.layer.spawntest`)
- Direct prefab soldier spawn

Archived under `Scripts/_archived/` and `Worlds/MP/HOB_WorthyIslands_Layers/_archived/`.

## Phase A validation checklist

Use GM-deployed PMC soldier. Record pass/fail in `docs/IMPLEMENTATION-STATUS.md`.

1. Join + GAME (client + server logs)
2. GM granted for KirbyHCI
3. Three gear crates near PMC spawn (Glock, M870, Vz61, AR-15 + ammo)
4. Four fleet vehicles at base offset
5. Destroy one vehicle → respawns
6. Doors mostly locked (residential); key prefab from door registry
7. WorldSim state poll lines; no hang

## Log grep patterns

**Server** (`Documents\My Games\ArmaReforgerServer-HCIOpsB\logs\logs_*\script.log`):

```
OnGameStateChanged = GAME
PlaytestHostGm: GAME_MASTER granted
RuntimeGameModeServices: spawned
BaseCrates: anchor from PMC spawn
VehicleRespawn: fleet
Bootstrap:.*127.0.0.1:8795
DeferredAmbient: enabled
```

**Client** (`Documents\My Games\ArmaReforger\logs\logs_*\script.log`):

```
OnGameStateChanged = GAME
Editor GM — respawn init skipped
```

**Ignore for now:** `HFB_LE` / `HFB_ARMY` faction friend errors (only PMC+CIV on layer).

## Later epic: spawn/join/player

After Phase A is green: pick game mode (Editor GM vs MP spawn mode), wire proper `SCR_SpawnLogic`, loadouts, possess lifecycle, remove respawn guard.
