# Claude — feature roadmap & toggle playbook

Enable **one feature at a time**, in order. Each tier lists likelihood to work, prerequisites, exact toggles, validation, and remaining gaps.

**Automated toggles (use these):**

```powershell
cd E:\Workspace\HCIOpsB\scripts
.\Apply-WorkbenchFeatureBaseline.ps1 -ClearCache   # Workbench + F00
.\Set-HCIOpsBFeatureProfile.ps1 -List
.\Set-HCIOpsBFeatureProfile.ps1 -Profile F01
.\Set-HCIOpsBFeatureProfile.ps1 -Next
```

Config: `config/feature-profiles.json` | Active: `config/active-feature-profile.txt`

**Default playtest profile** (`LOCAL_AMENITIES`) intentionally keeps strategic materialization **OFF** so Phase A base loop stays stable. Feature mode uses **F00** instead.

---

## How toggles work in this stack

### Layer / script toggles (no code change)

- Swap layer: `Try-WorkbenchLayer.ps1 <template>` or playtest start scripts.
- Start local WorldSim: `Start-HCIOpsBPlaytest.ps1 -Local` or `Start-LocalWorldSim.ps1`.

### GameMode / services toggles (prefab or layer attributes)

Primary files:

- `Prefabs/Systems/HOB_RuntimeGameModeServices.et` — default OFF/ON for managers.
- `HOB_WorldSimGameModeComponent` on layer GameMode — **profile overlay** applied at runtime.
- `HOB_IntegrationConfigComponent` — poll/apply feature modes.

Key enums (`HOB_IntegrationConfigComponent.c`):

| Attribute | Values | Meaning |
|-----------|--------|---------|
| `m_eMode` | STANDALONE / VPS | VPS = HTTP to WorldSim |
| `m_ePresenceMode` | OFF / LOCAL / VPS | Poll `/presence` |
| `m_bEnablePresenceApply` | bool | Spawn actors/sites from VPS snapshot |
| `m_bEnableStatePoll` | bool | Poll state/intel/relations/economy |
| `m_eWorldSimMechanicalMode` | OFF / LOCAL / VPS | Experimental mechanical tick owner |
| `m_eIntelDecodeMode` | OFF / LOCAL / VPS | Intel decode (mostly design) |
| `m_eStrategicCouncilMode` | OFF / LOCAL / VPS | Strategic council (mostly design) |

Playtest profiles (`HOB_WorldSimGameModeComponent.c`):

| Profile | WorldSim URL | Presence apply | Crates/fleet | Doors |
|---------|--------------|----------------|--------------|-------|
| `NONE` | as prefab | as prefab | as prefab | as prefab |
| `LOCAL_READONLY` | 127.0.0.1:8795 | **OFF** | OFF | OFF |
| `LOCAL_AMENITIES` | 127.0.0.1:8795 | **OFF** | **ON** | OFF |

To enable presence: set profile to custom or edit `ApplyToServicesEntity()` / prefab after bootstrap — **test on copy of layer**, not production HQ without backup.

### VPS toggles

- Seed data: `services/worldsim/app/store.py` → `default_state()`.
- Live admin: `GET/POST /v1/worldsim/admin/full` (token required).
- Dashboard: `https://hitcorp-intl.com/worldsim`.

---

## Priority order (enable in sequence)

| ID | Feature | Likelihood | Tier |
|----|---------|------------|------|
| **F01** | Trucking / cargo logistics | **High** | Playable now |
| **F02** | Faction sites (outposts, bases, safehouses) | **Medium** | VPS + partial game |
| **F03** | Faction strength / resources / morale / budget | **Medium** | VPS sim; weak game UI |
| **F04** | Faction group operations | **Low** | Design only |
| **F05** | Overt agents / actors | **Medium** | VPS + presence spawner |
| **F06** | Covert agents / spies / informants | **Low–Medium** | VPS cover_state; thin game loop |
| **F07** | HVTs / leadership | **Medium** | VPS + VIP detail spawn |
| **F08** | Individual homes | **Low** | `home_site_id` only |
| **F09** | Logging & mining companies (+ ops, HVTs) | **Low–Medium** | VPS seed; minimal game ops |

**Rule:** Do not enable F04–F09 until F01–F03 validated unless Kirby explicitly skips.

---

## F01 — Trucking system

**Likelihood: HIGH** — Most complete gameplay loop after Phase A amenities.

### What exists

| Piece | Path |
|-------|------|
| Cargo depot load | `HOB_CargoDepotComponent.c`, `Prefabs/Logistics/HOB_CargoDepot*.et` |
| M923 container auto-haul | `HOB_M923ContainerHaulComponent.c`, `HOB_M923_ContainerHaul.et` |
| Delivery manager | `HOB_CargoDeliveryManagerComponent.c` on runtime services |
| Route / ambush | `HOB_CargoDeliveryResolver.c`, `HOB_CargoAmbushController.c` |
| Receiver NPCs | `HOB_CargoDepotWorkerHelper.c`, `HOB_CargoReceiverThemeHelper.c` |

### Enable (Kirby request: "turn on trucking")

1. Ensure **full stack** playtest (needs HCIFactionsB M923 prefabs):
   ```powershell
   .\Restore-HCIOpsBPlaytest.ps1 -ClearCache
   .\Start-HCIOpsBPlaytest.ps1 -Local
   ```
2. Layer must include:
   - `HOB_CargoDepot` or `HOB_CargoDepot_Container` near PMC HQ, **or**
   - Spawn `HOB_M923_ContainerHaul` for auto-job on driver entry.
3. `HOB_CargoDeliveryManagerComponent` is already on `HOB_RuntimeGameModeServices.et` — no toggle needed.
4. GM deploy → drive M923 to depot → **Load cargo** OR board container-haul truck.

### Optional: tie destinations to live WorldSim sites

1. Start local WorldSim: port 8795 running.
2. On layer GameMode, temporarily set `LOCAL_READONLY` or custom profile with `m_bEnableStatePoll = true`.
3. Deliveries resolve via `HOB_CargoDeliveryResolver` — uses presence sites when available, else Worthy static fallback.

### Validate

- [ ] Load cargo at depot with empty M923 within ~18 m
- [ ] Map marker appears toward destination
- [ ] Receiver workers spawn at dropoff
- [ ] Unload completes within `m_fUnloadRadiusM`
- [ ] Ambush may trigger on hostile corridor (check logs)

### Pitfalls

- Missing HCIFactionsB → M923 prefab broken.
- No depot on layer → only container-haul path works.
- VPS off → still works via static fallback destinations.

### Remaining work

- Link delivery payouts to VPS `company_purse` / org budgets.
- Company-specific cargo themes at logging/quarry sites.

---

## F02 — Faction occupations / outposts / bases / safehouses

**Likelihood: MEDIUM** — VPS sites exist; game materialization needs presence apply.

### What exists

**VPS** (`store.py` → `hideouts` / sites): kinds include `outpost`, `safehouse`, `camp`, `military_base`, `pmc_base`, `company_hq`, `quarry`, `vip_house`, etc.

**Game:** `HOB_PresenceSpawner.c` spawns site markers + guards; `HOB_SiteMarker.et`; user actions destroy/disrupt sites (`HOB_WorldSimOpsActions.c`).

### Enable (Kirby request: "show faction sites in world")

**Prerequisites:** F01 optional; local or VPS WorldSim running.

1. Backup layer: copy `default.layer` → `default.layer.backup`.
2. Edit `default.layer.playtest-local` GameMode `HOB_WorldSimGameModeComponent` **or** patch `HOB_WorldSimGameModeComponent.ApplyToServicesEntity()` for a test branch:
   ```text
   integration.m_ePresenceMode = HOB_FEATURE_VPS;
   integration.m_bEnablePresenceApply = true;
   ```
3. Alternatively edit `HOB_RuntimeGameModeServices.et` → `HOB_IntegrationConfigComponent` defaults (affects all profiles — prefer profile-specific override).
4. Use layer with VPS mode: `Try-WorkbenchLayer.ps1 worldsim` or `-Local` with API up.
5. Restart server; join; wait 30s+ for polls.

### Validate

- [ ] `script.log` shows presence poll + apply lines (`HOB_WorldSimDebug`)
- [ ] Site markers near seeded coords (map / admin dashboard)
- [ ] Guards spawn within proximity rules
- [ ] Destroy site action reports to VPS

### Pitfalls

- Presence apply ON + broken factions GUIDs → Workbench/server instability — fix GUIDs first.
- Performance: many sites × proximity spawn — start with LOCAL_READONLY + small seed.
- No territory capture gameplay — sites are spawned markers, not capturable zones.

### Remaining work

- Occupation/control state per site.
- Safehouse raid gameplay tied to doors (F02 + doors).
- Map UI for site ownership.

---

## F03 — Faction strength, resources, morale, budget

**Likelihood: MEDIUM (VPS)** / **LOW (in-game feedback)**

### What exists

**VPS** (`store.py`):

- `orgs[].effectiveness`, desperation, purses
- `budgets` — prosperity, tax, police/military spend, happiness
- `civpop_mood` — safety, stability, income, comfort
- Endpoints: `/v1/worldsim/economy`, `/state`, `/relations`

**Game:** polls state when `m_bEnableStatePoll`; no player HUD for budget/morale yet.

### Enable (Kirby request: "run economy sim")

1. ```powershell
   .\Start-HCIOpsBPlaytest.ps1 -Local
   ```
   Ensures `127.0.0.1:8795` + state poll ON, presence OFF.
2. Open dashboard or `GET http://127.0.0.1:8795/v1/worldsim/economy?t=`
3. Watch tick via `/v1/worldsim/state`.

### Enable in-game effects (experimental)

- Requires design pass: wire QM costs, fleet fuel, crate restock to budget fields.
- `economy.py` is scaffold — logic lives in `store.py`.

### Validate

- [ ] Economy JSON changes over time (prosperity, purses)
- [ ] Mood vectors drift in state payload
- [ ] Org effectiveness drops after leadership kills (VPS events)

### Pitfalls

- Players won't see numbers unless UI added.
- Tuning constants in `default_state()` affect all factions — change one org at a time.

### Remaining work

- In-game finance desk / ERIS bulletins for budget news.
- Resource stockpiles (ammo, fuel) — **not modeled** yet.
- QM requisition costs tied to `company_purse`.

---

## F04 — Faction group operations

**Likelihood: LOW** — No dedicated code path.

### What exists

- Design in [WORLDSIM-DESIGN.md](./WORLDSIM-DESIGN.md) (coordinated multi-actor activities).
- VPS schedules individual activities, not player-squad group ops.

### Enable

**Not ready.** Do not toggle — requires new VPS activity types + game mission board.

### Recommended build order (when funded)

1. VPS: `group_op` activity with participant actor IDs + phase machine.
2. Game: `HOB_GroupOpManagerComponent` — register player squad, report milestones.
3. UI: radio/ERIS briefing + map objective.

### Validate (future)

- [ ] Multi-player op assigned from VPS
- [ ] Phase advances on reported events
- [ ] Failure/success affects org effectiveness

---

## F05 — Overt agents / actors

**Likelihood: MEDIUM** — Works with F02 presence apply.

### What exists

- VPS actors with `cover_state: OVERT`.
- `HOB_FactionRegistry.c` — overt syndicate/rebel/LE prefabs.
- `HOB_PresenceSpawner` materializes scheduled actors near players.

### Enable

Same toggles as **F02** (presence poll + apply ON).

Optional: filter seed in `store.py` to one org for testing.

### Validate

- [ ] Overt syndicate/enforcer prefabs spawn (not grey civ)
- [ ] Activities in state JSON match spawned roles
- [ ] Kill/capture reports update actor state in VPS

### Pitfalls

- Wrong prefab GUID → invisible or wrong faction hostility.
- SpawnCatalog must list vanilla stand-ins for Vanilla Core (no HFB).

### Remaining work

- Player tasking UI for overt encounters.
- Overt agent schedules visible on map (intel layer).

---

## F06 — Covert agents / investigators / spies / informants

**Likelihood: LOW–MEDIUM**

### What exists

- VPS: `cover_state: CIVILIAN` for syndicate; proof requirements on arrest in `store.py`.
- Game: covert prefab resolution in `HOB_FactionRegistry.c`; observe/seize phone actions (`HOB_WorldSimOpsActions.c`).
- `/v1/worldsim/intel`, `/intel/observe`, `/intel/seized-phone`.

### Enable

1. F02 + F05 baseline (presence + state poll).
2. Set `m_bEnableStatePoll = true` (already in LOCAL profiles).
3. Use intel endpoints or in-game **Observe** / **Seize phone** actions on spawned civs.

### Validate

- [ ] Civilian-looking actors spawn with syndicate org in VPS (hidden until intel)
- [ ] Observe action creates intel lead in VPS
- [ ] Arrest without proof fails or generates wrong intel (per sim rules)

### Pitfalls

- Indistinguishable from ambient civs — AC mod + deferred civ filter required.
- No dedicated undercover gameplay loop for players.

### Remaining work

- Informant recruitment missions.
- Investigator role + clearance (`HOB_ClearanceGateHelper.c` is stub — v1 allows all).

---

## F07 — HVTs / leadership

**Likelihood: MEDIUM**

### What exists

- VPS: `is_hvt: true` on actors; stronger org penalties on kill/capture.
- Game: `HOB_PresenceTypes.c` parses HVT flag; `HOB_PresenceSpawner.EnsureVipDetail` — CPO escort, transport.

### Enable

1. F02 presence apply ON.
2. Confirm seed HVTs in `store.py` (e.g. syndicate boss, company VIP).
3. Approach spawn zone — VIP detail should attach.

### Validate

- [ ] HVT spawns with escort detail
- [ ] Kill reports reduce org `effectiveness` in VPS state
- [ ] Dashboard shows HVT status change

### Pitfalls

- VIP spawn too close to PMC HQ → instant firefight — adjust seed coords for test.

### Remaining work

- HVT hunt mission chain + intel progression UI.
- Capture alive vs kill branching.

---

## F08 — Individual homes

**Likelihood: LOW**

### What exists

- VPS: `home_site_id` on actors; site kind `vip_house`.
- Doors: residential auto-lock policy in `HOB_AutoDoorLockManagerComponent` (disabled in LOCAL_AMENITIES).

### Enable (partial)

1. Enable F02 (site markers at home coords).
2. Enable door stack:
   - `HOB_AutoDoorLockManagerComponent.m_bEnableDoorIntegration = true`
   - `m_bEnableDoorLockScan = true`
   - `HOB_DoorRegistryComponent.m_bEnabled = true`
   - Requires **Breachable Doors** mod in stack — test carefully (join desync history).

### Validate

- [ ] Home site marker at actor `home_site_id`
- [ ] Residential doors lock per policy (when BD enabled)

### Pitfalls

- Breachable Doors + 72-mod stack caused RPL desync in past bisect — enable only with Kirby approval.
- No raid/interior placement for specific civilian homes on map.

### Remaining work

- Map residential sites to real building coords on Worthy.
- Home raid missions + loot persistence.

---

## F09 — Logging & mining companies (ops + HVTs)

**Likelihood: LOW–MEDIUM**

### What exists

**VPS seed:**

- Companies: `timber_union` (logging), `north_quarry_co` (mining).
- Sites: `timber_hq`, `north_quarry`, `company_docks_east`.
- `/v1/worldsim/companies` API.
- Company-sector actors with `is_hvt`.

**Game:** cargo can deliver to company sites as destinations (F01 resolver); no extraction/mining gameplay.

### Enable

1. F01 trucking ON.
2. F02 presence ON (company HQ markers).
3. Query companies:
   ```http
   GET http://127.0.0.1:8795/v1/worldsim/companies?t=
   ```
4. Optionally add cargo depot themed receivers at quarry/timber coords.

### Validate

- [ ] Delivery resolver picks company site as destination
- [ ] Company panel on dashboard shows purse + sites
- [ ] Company HVT spawns when presence apply ON

### Pitfalls

- No mine/tree extraction mechanics — purely narrative/economic sim.
- `syndicate:company` relation affects illegal backing — watch mood/budget side effects.

### Remaining work

- Company mission board (contracts, pay from `company_purse`).
- Logging convoy / quarry blast events as VPS activities.
- Tie F01 payouts to company liquidity.

---

## Suggested toggle session script (for Claude)

When Kirby says **"enable feature F0X"**:

1. Read this section for F0X.
2. Confirm prerequisites passed (or ask once if ambiguous).
3. Backup: `Copy-Item default.layer default.layer.pre-F0X`.
4. Apply toggles **only for F0X** — do not enable later tiers simultaneously.
5. Restart server; join; run validation checklist.
6. Log result in `IMPLEMENTATION-STATUS.md` (pass/fail + date).
7. If fail: revert layer backup; diagnose logs (`script.log`, WorldSim trace).

---

## What's done vs what needs doing (summary)

### Done (playtest-grade)

- Phase A base: spawn, GM, crates, fleet, QM, deferred services
- Cargo trucking core (F01)
- VPS strategic sim backend (budget, mood, relations, activities, companies)
- WorldSim bridge (poll, report, presence spawner code path)
- Faction prefab resolution + hostility
- Vanilla Core mission split (isolate ops from factions breakage)

### Partial (toggle + polish)

- Presence materialization (F02, F05, F07, F09)
- Intel actions (F06)
- Economy visible to players (F03)
- Company delivery theming (F01 + F09)

### Not started (design or stub only)

- Group operations (F04)
- Individual home raids (F08)
- Player resource stockpiles
- Strategic council / comms graph / intel decode game consumers
- Map prop runtime hide (playbook §7)
- Personal stash box (out of go-live scope)

---

## Cross-reference

- Toggle mechanics detail: [CLAUDE-MISSION-GUIDE.md](./CLAUDE-MISSION-GUIDE.md)
- Environment restore: [CLAUDE-CODE-HANDOFF.md](./CLAUDE-CODE-HANDOFF.md)
- Prefab work for new site props: [CLAUDE-PREFAB-AUTHORING.md](./CLAUDE-PREFAB-AUTHORING.md)
- Full sim contract: [WORLDSIM-DESIGN.md](./WORLDSIM-DESIGN.md)
