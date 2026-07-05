# HCIOpsB — ARMA Dev Mode Playbook (Ops Agent Long Form)

**Read this in full** when Kirby is doing sustained HCIOpsB development work (prefabs, scripts,
WorldSim, playtest loop, mod stack) — not just a one-line "is the server up" check. For quick
ops (start/stop/restart/health), the condensed SOP in
`ERIS2/config/ops-agent/includes/hciopsb-arma-dev.md` plus `Ops-Control.ps1` is enough.

This doc is the map. It does not duplicate the detail docs below — it tells you which one to
open for the task in front of you, plus the cross-cutting lessons that aren't written down
anywhere else yet.

---

## 1. What HCIOpsB is

**HCI Operation Worthwhile** — an ongoing, dedicated-server-hosted PMC base simulation on
Worthy Islands (Arma Reforger). Not a one-shot mission; it's meant to stay up, evolve, and be
playtested repeatedly. Kirby is the sole developer and sole admin of the dedicated server.

- **Repo:** `E:\Workspace\HCIOpsB` (own git history — **not** nested under HCIMission's git)
- **Faction/vehicle/character content:** sibling addon `hci-factionsb` (`9A7C4D1F3B5F6208`),
  referenced via junction — see `config/factionsb-root.path` / `Resolve-FactionsBRoot.ps1`
- **World:** `Worlds/MP/HOB_WorthyIslands.ent`, a sub-scene over the **Worthy Islands** workshop
  map (`596CB4A0AE84C08E`) — that parent map is a **read-only external mod**; HCIOpsB cannot
  edit or delete its props directly (see §7)
- **Mission header:** `Missions/25_HOB_WorthyIslands.conf`
- **Live web layer:** `services/worldsim` (FastAPI + SQLite) deployed to
  `https://hitcorp-intl.com/worldsim` — see `docs/WORLDSIM-GAMEMODE.md`
- **Legacy/unrelated:** `HCIMission` repo and `hci-ops` addon are a **different, older**
  Worthy Islands host stack. Do not mix their prefabs/scripts/mods into HCIOpsB.

---

## 2. Doc index (read the specific doc, don't guess)

| Doc | Read when |
|---|---|
| `docs/MISSION-DEV.md` | Day-to-day dev loop, current frozen/working feature table |
| `docs/PLAYTEST-LOOP.md` | Full playtest execution loop, root-cause history of past join failures |
| `docs/WORLDSIM-GAMEMODE.md` | Runtime services architecture, layer variants, VPS bridge debug tags |
| `docs/WORKBENCH-SETUP.md` | One-time / per-session Workbench layer setup, game mode components |
| `docs/WORKBENCH-PLACEMENT.md` | Minimum vs later prefab placement order on the layer |
| `docs/PREFAB-RULES.md` | **Read before touching any `.et` file.** Enfusion prefab authoring rules for this addon |
| `docs/PLAYTEST-GO-LIVE.md` | Minimal go-live checklist — what to place, what to skip for a live session |
| `docs/MODS.md` | Mod stack policy (~64-73 IDs), enforcement script, exclusions |
| `docs/IMPLEMENTATION-STATUS.md` | Snapshot of what's implemented/validated — **check the date**, it goes stale |
| `docs/WORLDSIM-DESIGN.md` | Simulation design (economy, politics, civpop mood, relations) |

If a doc and the live repo disagree, **trust the repo** and flag the doc as stale rather than
acting on outdated instructions.

---

## 3. Tool index — use these, don't improvise ad hoc commands

All paths relative to `E:\Workspace\HCIOpsB\Scripts` unless noted.

### Playtest (day-to-day loop)

| Script | Purpose |
|---|---|
| `Start-HCIOpsBPlaytest.ps1` | **Default loop entry point.** `-Local` (default) = `LOCAL_AMENITIES` profile (crates+fleet+WorldSim). `-JoinDebug` = emergency GM-only layer, no `HOB_RuntimeGameModeServices` |
| `Join-HCIOpsBPlaytest.ps1` | Join client. Must print `Mod list verified: N IDs match server log` — if it doesn't, stop and fix mod parity before playing |
| `Start-HCIOpsBWorldSim.ps1` | Dedicated server with VPS WorldSim API polling (`hitcorp-intl.com`) |
| `Start-HCIOpsBWorldSim.ps1 -Standalone` | Dedicated server, no API polling (offline dev) |
| `Start-LocalWorldSim.ps1` | Local FastAPI worldsim only, `http://127.0.0.1:8795` |
| `Join-HCIOpsBPmcSpawn.ps1` / `Start-HCIOpsBPmcSpawn.ps1` | PMC-specific spawn test variants |
| `Start-HCIOpsBPlaytestAsCop.ps1` / `...AsGRS.ps1` / `...AsION.ps1` | Faction-specific join variants for testing other factions |
| `Start-HCIOpsBPlaytestUntilJoin.ps1` | Loops server start until a join actually succeeds (flaky-boot debugging) |
| `Check-HCIOpsBAddonParity.ps1` | Compares server vs client `-addons` mod ID lists — run this first if join is kicked/rejected |
| `Collect-LatestWorkbenchLog.ps1` | Pulls the newest Workbench log for inspection after a freeze/crash |
| `Start-ReforgerScriptErrorWatcher.ps1` / `Dismiss-ReforgerScriptError.ps1` | Watches for/dismisses the in-game red script-error popup during dev sessions |
| `_ComparePlaytestMods.ps1` | Lower-level mod list diff helper (currently flagged for fixing in the validation-matrix backlog) |

### Workbench / world editing

| Script | Purpose |
|---|---|
| `Apply-WorkbenchF5Lite.ps1` | Purges `E:\ReforgerAddons\addons` to the HCIOpsB allowlist, then opens Workbench. `-WorldSim` = full ~73-mod stack (matches dedicated server). No flag = terrain-only, lighter. `-F5` = swaps to F5-playtest layer first. `-ClearCache` = rebuild `resourceDatabase.rdb` from scratch (use after GUID collisions or duplicate-GUID freezes) |
| `Setup-Workbench.ps1` | Called automatically by `Apply-WorkbenchF5Lite.ps1` — enforces the addon allowlist (`presets/mods.hci-opsb.txt` + `mods.factionsb-compile.txt` + local junctions) |
| `Try-WorkbenchLayer.ps1 <variant>` | Swaps `default.layer` to a named variant (`worldsim`, `worldsim-standalone`, `f5bare`, etc.) before reopening Workbench |
| `Move-HCIFactionsBOutOfOpsB.ps1` | One-time fix if `hci-factionsb/` ended up nested inside HCIOpsB instead of as a sibling |
| `Resolve-FactionsBRoot.ps1` / `Relink-HCIFactionsBJunctions.ps1` | Fix broken junctions to the factionsb addon |
| `Sync-MissingHCIOpsBMods.ps1` / `Consolidate-HCIAddonStores.ps1` / `_AuditAddonStore.ps1` | Mod store hygiene — use when Workbench complains about missing/duplicate workshop mods |
| `Download-TacticalPatchesPack.ps1` | Fetches a specific compile-only dependency |

### Ops authority (cross-repo, from ERIS2)

```powershell
powershell -ExecutionPolicy Bypass -File E:\Workspace\ERIS2\scripts\Ops-Control.ps1 `
  -Action <Status|Check|Start|Restart|Stop|Heal> -Target arma-opsb [-Json]
```

- `arma-opsb` = HCIOpsB dedicated server, profile `ArmaReforgerServer-HCIOpsB`, UDP 2001.
- Shares UDP 2001 with `arma` (legacy HCIMission Worthy stack) — **only one runs at a time**.
- `Start`/`Restart -Target arma-opsb` internally calls `Start-HCIOpsBPlaytest.ps1` — same script
  you'd run by hand, so behavior matches manual dev sessions.
- Never restart if players may be connected without asking first, unless the message explicitly
  asked for a restart or the server is confirmed crash-looping.

---

## 4. Prefab authoring — hard-won rules (see `docs/PREFAB-RULES.md` for the full table)

These bit us repeatedly enough to repeat here even though they're also in `PREFAB-RULES.md`:

1. **UTF-8 BOM kills prefabs.** Never save `.et`/`.et.meta` with `Set-Content -Encoding utf8`
   (PowerShell adds a BOM) — result is an empty shell with zero components. Use `utf8NoBOM` or a
   proper editor.
2. **Root `ID "HEX"` — no braces, no copying the parent's internal ID.** `ID "{GUID}"` breaks
   inheritance. Every `.et` needs an `ID` matching its `.et.meta` `Name` GUID exactly (props
   *and* characters).
3. **One `ActionsManagerComponent` per entity, period.** If the parent prefab already has one
   (most vanilla interactable props do — radios, arsenal boxes, tablets, wallets), **override its
   GUID** and add actions via `additionalActions` only. Adding a *second* manager with a new GUID
   produces a broken/duplicate template — this is the exact bug class that broke
   `HOB_QuartermasterDesk` (fixed by reparenting to `Glass_100x42`, a vanilla prop with **no**
   parent ActionsManager, and adding exactly one new manager).
4. **Never put `ActionsManagerComponent` on a character/NPC prefab.** Causes invisible/broken
   character meshes. For a visual clerk/NPC, parent a **complete hci-factionsb character** (e.g.
   `HFB_LE_Detective_Jeans`) with no interaction components at all — interactions live on a
   separate object at the same location.
5. **Vanilla assets first.** Before parenting to anything in `reloadz-ref` or another workshop
   extract, check whether a vanilla prop already does the job — see HCIMission's
   `vanilla-assets-first` rule. `hci-factionsb` may depend on Reloadz; **HCIOpsB does not** use
   Reloadz at all (see `docs/MODS.md` exclusions).
6. **Canary-test new patterns before building the real amenity.** `Prefabs/Debug/HOB_PrefabCanary_*.et`
   validate each proven pattern (prop+script, radio+script, glass+actions, visible character). If
   a new amenity is misbehaving, reproduce the pattern on a canary first — cheaper to debug.
7. **F7, then delete stale layer instances**, then place a fresh copy from the resource browser.
   If thumbnails stay grey/blue-icon after a fix, `Apply-WorkbenchF5Lite.ps1 -ClearCache` before
   assuming the fix didn't work — stale `resourceDatabase.rdb` cache is a common false negative.

---

## 5. Playtest loop — fast reference

```powershell
cd E:\Workspace\HCIOpsB\Scripts
.\Start-HCIOpsBPlaytest.ps1          # -Local LOCAL_AMENITIES (default)
.\Join-HCIOpsBPlaytest.ps1           # must print "Mod list verified: N IDs match server log"
```

In-game: wait ~5s for GM grant → **J** → deploy PMC soldier at **HFB PMC Base**. Auto-spawn,
possess bootstrap, and `SCR_MenuSpawnLogic` are **frozen/archived** until Phase A is fully green
(see `docs/MISSION-DEV.md` for exactly what's frozen and why).

Emergency fallback if runtime services are the suspected problem:

```powershell
.\Start-HCIOpsBPlaytest.ps1 -JoinDebug
```

**Mod parity is load-bearing.** Server and client must use the *exact* same `-addons` ID list
(currently ~72-73 IDs from `presets/mods.hci-opsb.txt`) or the server kicks the client as
"possibly unauthorized." `Check-HCIOpsBAddonParity.ps1` catches this before you waste a session
debugging a phantom gameplay bug that's actually a mod mismatch.

---

## 6. WorldSim / runtime services architecture

- **Layer variants** (`Worlds/MP/HOB_WorthyIslands_Layers/`): `default.layer.playtest-standalone`
  (default playtest), `default.layer.playtest-vps` (VPS polling), `default.layer.playable`
  (join-debug, `m_bSkipRuntimeServices 1`), `default.layer.f5bare` (Workbench F5 — services spawn
  ~1.5s after F5 via `HOB_RuntimeGameModeServicesSpawner` so Workbench doesn't hang on open).
- **`HOB_RuntimeGameModeServices.et`** is a **bare `GenericEntity`** (no vanilla parent GUID) on
  purpose — inheriting RadioSmall/Loudspeaker parents here freezes Workbench on world open. Do
  **not** "fix" this by giving it a mesh parent.
- **`resourceDatabase.rdb`** must be F7-compiled at least once for prefab GUID
  `{8F3C91D400000122}` to resolve on the dedicated server; deploy scripts auto-copy it when >10KB.
- **Debug log tags:** `[HOB][WorldSim:rest|presence|spawn|response|health|stall|summary|lifecycle|pump|defer|event]`.
  `[WorldSim:stall]` = REST callback hung >15s. `[WorldSim:pump] TickResponsePump slow` =
  presence/spawn work blocking the frame. `[WorldSim:health] healthy=false` = degraded mode
  (VPS unreachable) — gameplay should continue on cached state, not hang.
- Full detail: `docs/WORLDSIM-GAMEMODE.md`.

---

## 7. Worthy Islands map props — what you can and can't do

The parent map (`596CB4A0AE84C08E`) is an external workshop mod. HCIOpsB's `.ent` is a
**sub-scene layered on top**, not an editable copy:

- You **cannot** unlock/delete parent-layer props from the HCIOpsB mission — Workbench "unlock"
  on a locked parent SubScene layer typically does nothing, because the source layer belongs to
  the other addon.
- Workbench can sometimes toggle a prop's **Visible** flag if the prop instance is individually
  selectable in the sub-scene — this is inconsistent, not a reliable fix.
- Reliable options if a map prop needs to go away: (a) edit the Worthy Islands addon directly
  (out of scope unless Kirby explicitly wants to fork it), (b) cover it with an HCIOpsB-owned
  prop, or (c) a runtime cleanup component that hides/despawns matching entities near known
  coordinates at game start (not yet implemented — needs exact coords from Kirby before writing).

---

## 8. Current known-good state vs frozen/out-of-scope

Frozen until Phase A validation is fully green (see `docs/MISSION-DEV.md` "Frozen" table and
`docs/IMPLEMENTATION-STATUS.md` "Remaining manual steps"): auto-spawn on connect, client possess
bootstrap, `SCR_MenuSpawnLogic` mods, the old spawn-test layer, direct prefab soldier spawn,
custom `HOB_QuartermasterDeskNpc` visual mesh (use `HFB_LE_Detective_Jeans` instead for a
visual-only clerk).

Before claiming something is "done," check `docs/IMPLEMENTATION-STATUS.md`'s date and "Remaining
manual steps" — it is hand-maintained and can lag the repo in either direction.

---

## 9. Scope boundaries specific to ARMA dev work

- Never restart a dedicated server that may have players connected unless asked or confirmed —
  same rule as general ops authority, worth repeating because ARMA dev sessions often involve
  rapid restart cycles.
- Never publish to Workshop, delete mod folders, or run addon-store `-Purge` without an explicit
  Kirby go-ahead.
- HCIOpsB has its **own git history**, separate from HCIMission — don't assume commands or
  commit conventions from one apply to the other.
- Prefer the smallest correct fix. A broken prefab is almost always one of: BOM, braced ID,
  duplicate ActionsManager, missing `.meta`, or stale layer/cache — check those five before
  redesigning an amenity from scratch.
- Trust Kirby's in-game reports ("invisible," "broken," "still two managers") as verified signal
  — he's diagnosing correctly even when he doesn't have the exact prefab syntax; find the root
  cause in the five-bug list above rather than re-litigating whether the report is accurate.
