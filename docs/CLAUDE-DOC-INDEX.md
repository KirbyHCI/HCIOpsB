# Claude Code — documentation index

Start here. Each doc is written for an agent with **no prior chat context**.

| Read first | Doc | When to open |
|------------|-----|--------------|
| 1 | [CLAUDE-CODE-HANDOFF.md](./CLAUDE-CODE-HANDOFF.md) | Environment, restore commands, what breaks vs works |
| 2 | [CLAUDE-FEATURE-ROADMAP.md](./CLAUDE-FEATURE-ROADMAP.md) | **Enable features one at a time** (F00–F09) — see also `Set-HCIOpsBFeatureProfile.ps1` |
| 2b | [MISSION-STATUS.md](./MISSION-STATUS.md) | What's functional now + recommended enable order |
| 3 | [CLAUDE-MISSION-GUIDE.md](./CLAUDE-MISSION-GUIDE.md) | HCIOpsB mission, layers, WorldSim bridge, playtest loops |
| 4 | [CLAUDE-PREFAB-AUTHORING.md](./CLAUDE-PREFAB-AUTHORING.md) | Workbench / ARTM prefabs — create, edit, pitfalls |
| 5 | [CLAUDE-HCI-ADDONS-GUIDE.md](./CLAUDE-HCI-ADDONS-GUIDE.md) | hci-factionsb, hci-patches, Register scripts, assets |

## Existing repo docs (detail, not duplicated)

| Doc | Role |
|-----|------|
| [WORKBENCH-SETUP.md](./WORKBENCH-SETUP.md) | Exact Workbench layer + F5 incantations |
| [PREFAB-RULES.md](./PREFAB-RULES.md) | HCIOpsB prefab canaries + cargo depot flows |
| [OPS-AGENT-ARMA-DEV-PLAYBOOK.md](./OPS-AGENT-ARMA-DEV-PLAYBOOK.md) | Long-form map of scripts and architecture |
| [PLAYTEST-GO-LIVE.md](./PLAYTEST-GO-LIVE.md) | Minimum go-live checklist |
| [MISSION-DEV.md](./MISSION-DEV.md) | Phase A frozen vs working |
| [WORLDSIM-DESIGN.md](./WORLDSIM-DESIGN.md) | Strategic sim contract (target state) |
| [WORLDSIM-GAMEMODE.md](./WORLDSIM-GAMEMODE.md) | Runtime services + layer variants |
| [IMPLEMENTATION-STATUS.md](./IMPLEMENTATION-STATUS.md) | Snapshot of done/remaining (may lag) |

## Repo roots

| Path | Git | Purpose |
|------|-----|---------|
| `E:\Workspace\HCIOpsB` | Own repo | Mission + scripts + WorldSim service |
| `E:\Workspace\HCIMission` | Own repo | hci-factionsb, hci-patches, shared scripts |

## Hard rules (all docs)

- **Do not** `Register-HCIFactionsB.ps1 -ForceOverwrite` unless Kirby explicitly asks.
- **Do not** reset PMC HQ layer coords to 1250/3168 — HQ is ~1871/2850.
- **Trust** Kirby's in-game reports over theoretical "should work."
- **Vanilla assets first** — S105 = vanilla Sarka; Reloadz ref paths are not Sarka UVs.
- **No git commits** unless Kirby asks.

## Quick restore (when lost)

```powershell
cd E:\Workspace\HCIOpsB
.\scripts\Restore-HCIOpsBPlaytest.ps1 -ClearCache
.\scripts\Start-HCIOpsBPlaytest.ps1 -Local
```

**Feature-toggle Workbench (WorldSim off, F00):**

```powershell
cd E:\Workspace\HCIOpsB\scripts
.\Apply-WorkbenchFeatureBaseline.ps1 -ClearCache
```

**Full stack Workbench (addon testing, PMC HQ, all HCI projects):**

```powershell
cd E:\Workspace\HCIOpsB\scripts
.\Apply-WorkbenchFullStack.ps1 -ClearCache
```
