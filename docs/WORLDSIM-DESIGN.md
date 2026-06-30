# HCIOpsB WorldSim Design Contract

This document defines the authoritative simulation behavior Codex is expected to build.

## High-level model

- **VPS authoritative (persistent):** strategic simulation state
- **Game authoritative (ephemeral physical truth):** combat, captures, raids, loot, player position
- **Bridge:** async HTTP (`HOB_RestClient`) with idempotent event reporting

## Factions

- CivGov (civilian government, weekly elections)
- MilCom (military under CivGov budget, coup-capable under specific conditions)
- Police/PSB (overt law enforcement)
- Rebels/FIA (overt political violence)
- Syndicate (covert-by-default criminal organization)
- Companies (logging/mining/enterprise actors)
- CivPop (mood vectors and vote behavior)
- Press (investigative exposure pressure)

## Actor roles

- leadership: commanders, lieutenants, bosses, ministers, officers, company VIPs
- specialists: saboteurs, recruiters, assassins, bomb-makers, forgers, smugglers
- covert mesh: informants, undercovers, spies, sympathizers

Every actor tracks:

- org and role
- current state (`AT_LARGE`, `TRAVELING`, `AT_EVENT`, `CAPTURED`, `KILLED`)
- home site and current zone
- phone number and contact edges
- cover state (`CIVILIAN` or `OVERT` for syndicate flows)

## Sites

- rebel camps, outposts, safehouses
- syndicate safehouses, shell offices, clubs, boss houses
- recurring meeting places
- company HQs, logging/mining sites
- government and military facilities

Destroying sites and removing leadership degrades org effectiveness. Sufficient sustained degradation can destroy an org.

## Activity families

- meetings, councils, handoffs
- bombings, sabotage, assassinations
- weapons trades, smuggling, racketeering, heists
- recruitment and influence activity
- police raids, stings, tax enforcement
- protests and press exposures

All activity is schedulable and inferable from evidence with imperfect confidence.

## Intel/proof model

- discovery progression: `UNKNOWN -> SUSPECTED -> CONFIRMED`
- leads have uncertainty radius, reliability, and possible misdirection
- seized phones produce contacts/messages/leads
- syndicate arrests require evidence when target is under civilian cover
- overt syndicate behavior (heists, armed handoffs, resisting raids, attacks) removes proof burden

## Rough budget simulation

Budgets are intentionally approximate and directional:

- civ prosperity from peace/undisturbed business
- CivGov tax from civilians, companies, and criminal fines
- police and military funded from CivGov budget allocation
- rebel, syndicate, and company purses from their activities

Budgets influence:

- faction happiness and confidence
- operational tempo and preferred activity types
- law enforcement density and response quality
- relation shifts and strategic priorities

## Persistence guarantees

- strategic state lives in VPS SQLite
- game keeps short-lived ops cache and report replay queue for temporary VPS downtime
- event reports include idempotency keys
- restart of game server must not wipe strategic world state

## Dashboard requirement

`/worldsim` provides a full, token-gated god's-eye view:

- faction and budget panel
- full actor roster with cover and state
- site map/table
- activity timeline
- relation graph
- election/policy/mood panel
- rolling event log

This dashboard is for operators/designers and is intentionally broader than player in-game intel.
