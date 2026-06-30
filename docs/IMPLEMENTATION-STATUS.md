# HCIOpsB Implementation Status

This file tracks what is implemented right now in repo and deployed worldsim service.

## Done in this pass

- VPS worldsim service (`FastAPI + SQLite`) running at:
  - `https://hitcorp-intl.com/worldsim`
  - `https://hitcorp-intl.com/v1/worldsim/*` (token-protected)
- Dynamic sim systems:
  - activity scheduling, activation/resolution
  - dynamic syndicate cover (civilian vs overt)
  - rough budget simulation (prosperity, tax, police/military, org purses, happiness)
  - civpop mood model (safety/stability/income/comfort)
  - relation drift model (`rebel:syndicate`, `syndicate:company`, `civgov:milcom`)
  - protest scheduling trigger
- API surface:
  - `/v1/worldsim/health`
  - `/v1/worldsim/state`
  - `/v1/worldsim/presence`
  - `/v1/worldsim/events/report`
  - `/v1/worldsim/intel`
  - `/v1/worldsim/intel/observe`
  - `/v1/worldsim/intel/seized-phone`
  - `/v1/worldsim/relations`
  - `/v1/worldsim/economy`
  - `/v1/worldsim/politics`
  - `/v1/worldsim/companies`
  - `/v1/worldsim/admin/full`
- Dashboard improvements:
  - policy panel
  - civpop mood panel
  - companies panel
  - map view with org/activity filters
  - full admin state rendering
- Game-side M1-M3 managers/scripts:
  - `HOB_AutoSpawnLogic` (forces HFB_PMC when forced faction not set)
  - `HOB_BaseCrateManagerComponent`
  - `HOB_VehicleRespawnManagerComponent`
  - `HOB_PlaytestBootstrapComponent`
  - `HOB_WorldSimClient` session/polling + response cache + parsed presence sync
  - `HOB_RestClient` queued async RestApi client (retry/backoff + replay semantics)
  - `HOB_PresenceSpawner` dynamic actor/site/security spawning with proximity despawn
  - `HOB_ResponseManager` LE/EMS/PMC response spawning from worldsim response activities
  - `HOB_SpawnCatalogComponent` + `HOB_FactionRegistry` prefab resolution layer
  - `HOB_FactionRelationsComponent` HFB faction-hostility wiring
  - Door stack: `HOB_DoorLockComponent`, `HOB_KeyItemComponent`, `HOB_DoorRegistryComponent`, `HOB_UnlockDoorAction`
  - worldsim event/intel user actions (`Scripts/Game/UserActions/HOB_WorldSimOpsActions.c`)
  - player-death report bridge (`Scripts/Game/WorldSim/Modded/SCR_RespawnSystemComponent_HOBWorldSim.c`)
- Mission shell:
  - `Missions/25_HOB_WorthyIslands.conf`
  - `Worlds/MP/HOB_WorthyIslands.ent`
  - `Prefabs/Systems/HOB_RuntimeGameModeServices.et`
- Deployment scripts:
  - fixed `$PSScriptRoot` default-path issue in deploy scripts
  - redeploy verified successfully

## Validated

- Local tests: `python -m pytest` (6 passing tests in `services/worldsim/tests`)
- VPS service deployment: successful
- Dashboard page reachable publicly
- Token-protected worldsim endpoints respond correctly with valid token
- Query-param token auth (`?t=`) verified against deployed service for Reforger compatibility

## Remaining manual steps

- **Do not** place `HOB_RuntimeGameModeServices.et` on `default.layer` for Workbench F5. Prefab is a bare `GenericEntity` (no vanilla parent GUID) — inherited RadioSmall/Loudspeaker parents freeze Workbench on world open.
- Assign final crate item prefab resources and Gatoma prefab resource in component attributes.
- Run dedicated session validation (spawn, crate issue loop, vehicle destroy/idle respawn, worldsim response flow, door lock/key flow).
