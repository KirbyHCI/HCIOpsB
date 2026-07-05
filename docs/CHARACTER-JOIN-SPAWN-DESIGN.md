# HCIOpsB Character Join / Spawn Design

This document defines the low-risk path from current playtest join flow to a proper game mode.

## Current state

- Runtime character backend exists:
  - `Scripts/Game/Character/HOB_PlayerAccountStore.c`
  - `Scripts/Game/Character/HOB_CharacterServicesComponent.c`
  - `Scripts/Game/GameMode/Managers/HOB_DirectSpawnBootstrapComponent.c`
- Current default playtest remains GM-first (`J` deploy) unless `-SpawnAs` is used.
- `-SpawnAs` now injects `HOB_DirectSpawnBootstrapComponent` into the active layer for direct spawn tests.

## Target architecture

```mermaid
flowchart LR
    PlayerJoin --> IdentityResolve
    IdentityResolve --> RosterLoad
    RosterLoad --> JoinDialog
    JoinDialog --> CharacterSelect
    CharacterSelect --> ServerApprove
    ServerApprove --> DirectSpawn
    DirectSpawn --> CredentialApply
    CredentialApply --> CheckpointRestore
```

## Approach comparison

| Approach | Pros | Cons | Recommended use |
|---|---|---|---|
| A. Keep Editor GM + J | Stable now, lowest risk, no spawn-request edge cases | Not a proper game loop; manual deployment required | Immediate troubleshooting and fallback |
| B. DirectSpawn bootstrap | Already implemented; works with `CharacterServices`; fast to ship | No join/roster UI; bypasses vanilla spawn menu UX | Next ship target (short term) |
| C. Join dialog + DirectSpawn | Proper player-facing roster/create/select flow; reuses configurable dialog stack | More client/server glue and RPC work | Medium-term feature completion |
| D. Custom game mode spawn handler | Production-grade join lifecycle and spawn rules | Highest complexity and migration risk from Editor mode | Long-term hardening milestone |

## Phase plan

### Phase B1 (now): direct-spawn ship

- Keep `GameMode_Editor_Full`.
- Use `Start-HCIOpsBPlaytest.ps1 -Local -SpawnAs <preset>` for dedicated auto-body tests.
- Ensure `HOB_CharacterServicesComponent` remains attached in `Prefabs/Systems/HOB_RuntimeGameModeServices.et`.

Acceptance:

- Player joins dedicated server and receives a controlled body without `J`.
- Character credential is applied to spawned body.

### Phase B2: roster dialog gate

- Add `Configs/Dialogs/HOB_CharacterDialogs.conf`.
- Add `Scripts/Game/Character/HOB_CharacterJoinDialog.c` (ConfigurableDialog-based).
- Add server RPC flow:
  1. On connect, load roster by persistent ID.
  2. Open select/create dialog.
  3. Call `SelectCharacter` on confirm.
  4. Trigger DirectSpawn only after valid active character exists.

Acceptance:

- No auto-default character selection when roster exists.
- Spawn blocked until user selects/creates one.

### Phase B3: checkpoint v1

- Add disconnect checkpoint save (position + inventory + health).
- Restore checkpoint after spawn.
- Keep this independent from dialog rollout to reduce coupling.

Acceptance:

- Rejoin restores last valid checkpoint for selected character.

### Phase C/D: game mode migration

- Move off `GameMode_Editor_Full` toward custom spawn lifecycle (`SCR_SpawnHandlerComponent`).
- Reintroduce menu-driven spawn only after dedicated stability parity is proven.

## Non-goals for this cycle

- No SEKA/Zeliks dependencies.
- No register/regeneration scripts for this character flow.
- No forced switch to `SCR_MenuSpawnLogic` while dedicated regression risk is unresolved.

