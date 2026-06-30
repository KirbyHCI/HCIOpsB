"""SQLite-backed state store and simulation logic."""

from __future__ import annotations

import copy
import json
import os
import random
import sqlite3
import threading
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

from app.discord_feed import maybe_daily_discord, post_bulletins
from app.models import EventReportRequest
from app.news import maybe_daily_digest, process_news


MAX_EVENT_LOG = 400
SESSION_TIMEOUT_SECONDS = int(os.getenv("WORLDSIM_SESSION_TIMEOUT_SECONDS", "120"))
DISCORD_DAILY_INTERVAL_SECONDS = int(os.getenv("WORLDSIM_DISCORD_DAILY_INTERVAL_SECONDS", "86400"))
WORLD_BOUNDS = {"min_x": 300.0, "max_x": 2800.0, "min_z": 250.0, "max_z": 3400.0}
ECON_TICK_CADENCE = 5


def _now_iso() -> str:
    return datetime.now(timezone.utc).isoformat()


def _clamp(value: float, lo: float, hi: float) -> float:
    return max(lo, min(hi, value))


def _distance_sq(x1: float, z1: float, x2: float, z2: float) -> float:
    dx = x1 - x2
    dz = z1 - z2
    return dx * dx + dz * dz


def _mean_revert(current: float, target: float, rate: float) -> float:
    return current + ((target - current) * rate)


def _activity_is_overt(activity_type: str) -> bool:
    return activity_type in {
        "HEIST",
        "WEAPONS_TRADE",
        "ARMED_HANDOFF",
        "ATTACK",
        "RESIST_RAID",
        "BOMBING",
        "ASSASSINATION",
        "SABOTAGE",
    }


def default_state() -> dict[str, Any]:
    """Seed world state for first boot."""
    return {
        "world_id": "hciopsb-main",
        "tick": 0,
        "sim_time_minutes": 0,
        "next_election_eta_minutes": 7 * 24 * 60,
        "ruling_party": "Centralist Coalition",
        "policy": {
            "defense_budget_ratio": 0.54,
            "police_budget_ratio": 0.46,
            "drug_strictness": 0.62,
            "pmc_oversight": 0.48,
            "public_order_focus": 0.57,
        },
        "civpop_mood": {
            "safety": 58.0,
            "stability": 61.0,
            "income": 62.0,
            "comfort": 60.0,
        },
        "orgs": {
            "rebel": {"effectiveness": 1.0, "purse": 52.0, "desperation": 28.0},
            "syndicate": {"effectiveness": 1.0, "purse": 61.0, "wealth": 64.0},
        },
        "budgets": {
            "civ_prosperity": 63.0,
            "civgov_tax_income": 54.0,
            "police_budget": 25.0,
            "military_budget": 29.0,
            "rebel_purse": 52.0,
            "syndicate_purse": 61.0,
            "company_purse": 66.0,
            "criminal_fines": 12.0,
            "happiness": 59.0,
        },
        "priorities": {
            "civgov": "police_stability",
            "milcom": "contain_rebel_camps",
            "rebel": "recruitment_and_sabotage",
            "syndicate": "profit_with_low_visibility",
            "companies": "maintain_extraction",
        },
        "actors": [
            {
                "uid": 1001,
                "name": "Ruben Calder",
                "org": "rebel",
                "role": "leader",
                "state": "AT_LARGE",
                "x": 1320.0,
                "z": 1260.0,
                "home_site_id": "rebel_outpost_north",
                "cover_state": "OVERT",
                "phone": "555-1001",
                "is_hvt": True,
                "contacts": [1002, 2001, 3001],
            },
            {
                "uid": 1002,
                "name": "Nadia Velez",
                "org": "rebel",
                "role": "recruiter",
                "state": "AT_LARGE",
                "x": 580.0,
                "z": 860.0,
                "home_site_id": "rebel_safehouse_woods",
                "cover_state": "OVERT",
                "phone": "555-1002",
                "is_hvt": False,
                "contacts": [1001, 4001],
            },
            {
                "uid": 2001,
                "name": "Viktor Sanev",
                "org": "syndicate",
                "role": "boss",
                "state": "AT_LARGE",
                "x": 930.0,
                "z": 940.0,
                "home_site_id": "syndicate_club_central",
                "cover_state": "CIVILIAN",
                "phone": "555-2001",
                "is_hvt": True,
                "contacts": [2002, 3001, 5001],
            },
            {
                "uid": 2002,
                "name": "Lena Kiro",
                "org": "syndicate",
                "role": "fixer",
                "state": "AT_LARGE",
                "x": 430.0,
                "z": 580.0,
                "home_site_id": "syndicate_harbor_front",
                "cover_state": "CIVILIAN",
                "phone": "555-2002",
                "is_hvt": False,
                "contacts": [2001, 4002],
            },
            {
                "uid": 3001,
                "name": "Mara Colfax",
                "org": "civgov",
                "role": "minister",
                "state": "AT_LARGE",
                "x": 1500.0,
                "z": 620.0,
                "home_site_id": "assembly_complex",
                "cover_state": "OVERT",
                "phone": "555-3001",
                "is_hvt": True,
                "contacts": [3002, 2001],
            },
            {
                "uid": 3002,
                "name": "Ishaan Reeve",
                "org": "milcom",
                "role": "colonel",
                "state": "AT_LARGE",
                "x": 2625.0,
                "z": 420.0,
                "home_site_id": "milcom_base_north",
                "cover_state": "OVERT",
                "phone": "555-3002",
                "is_hvt": True,
                "contacts": [3001, 4003],
            },
            {
                "uid": 4001,
                "name": "Solana Marin",
                "org": "company",
                "role": "logging_vip",
                "state": "AT_LARGE",
                "x": 1680.0,
                "z": 2100.0,
                "home_site_id": "timber_hq",
                "cover_state": "OVERT",
                "phone": "555-4001",
                "is_hvt": True,
                "contacts": [1002, 2002, 4002],
            },
            {
                "uid": 5001,
                "name": "Nina Prado",
                "org": "press",
                "role": "investigator",
                "state": "AT_LARGE",
                "x": 910.0,
                "z": 900.0,
                "home_site_id": "media_house_central",
                "cover_state": "CIVILIAN",
                "phone": "555-5001",
                "is_hvt": False,
                "contacts": [2001, 3001, 4001],
            },
        ],
        "hideouts": [
            {"id": "rebel_camp_west", "org": "rebel", "kind": "camp", "x": 480.0, "z": 380.0, "destroyed": False},
            {"id": "rebel_outpost_north", "org": "rebel", "kind": "outpost", "x": 1350.0, "z": 1250.0, "destroyed": False},
            {"id": "rebel_safehouse_woods", "org": "rebel", "kind": "safehouse", "x": 575.0, "z": 855.0, "destroyed": False},
            {"id": "syndicate_harbor_front", "org": "syndicate", "kind": "shell_office", "x": 420.0, "z": 580.0, "destroyed": False},
            {
                "id": "syndicate_club_central",
                "org": "syndicate",
                "kind": "club_house",
                "x": 915.0,
                "z": 935.0,
                "destroyed": False,
                "security": {"provider": "syndicate", "slots": 2},
            },
            {
                "id": "assembly_complex",
                "org": "civgov",
                "kind": "government_hq",
                "x": 1500.0,
                "z": 620.0,
                "destroyed": False,
                "security": {"provider": "le", "slots": 2},
            },
            {
                "id": "milcom_base_north",
                "org": "milcom",
                "kind": "military_base",
                "x": 2625.0,
                "z": 420.0,
                "destroyed": False,
                "security": {"provider": "army", "slots": 3},
            },
            {
                "id": "timber_hq",
                "org": "company",
                "kind": "company_hq",
                "x": 1680.0,
                "z": 2100.0,
                "destroyed": False,
                "security": {"provider": "pmc", "slots": 2},
            },
            {
                "id": "north_quarry",
                "org": "company",
                "kind": "quarry",
                "x": 2240.0,
                "z": 1780.0,
                "destroyed": False,
                "security": {"provider": "pmc", "slots": 2},
            },
            {"id": "media_house_central", "org": "press", "kind": "media", "x": 930.0, "z": 910.0, "destroyed": False},
            {"id": "police_hq_central", "org": "civgov", "kind": "police_hq", "x": 1540.0, "z": 710.0, "destroyed": False},
            {"id": "gendarmerie_post_south", "org": "civgov", "kind": "gendarmerie_post", "x": 1210.0, "z": 2460.0, "destroyed": False},
            {"id": "gign_base_west", "org": "civgov", "kind": "gign_base", "x": 760.0, "z": 1220.0, "destroyed": False},
            {"id": "hospital_main", "org": "civgov", "kind": "hospital", "x": 1420.0, "z": 980.0, "destroyed": False},
            {
                "id": "pmc_base_ops",
                "org": "company",
                "kind": "pmc_base",
                "x": 1250.0,
                "z": 3168.0,
                "destroyed": False,
                "security": {"provider": "pmc", "slots": 3},
            },
            {
                "id": "vip_house_south",
                "org": "company",
                "kind": "vip_house",
                "x": 1740.0,
                "z": 1920.0,
                "destroyed": False,
                "security": {"provider": "pmc", "slots": 2},
            },
            {
                "id": "company_docks_east",
                "org": "company",
                "kind": "dock",
                "x": 2430.0,
                "z": 1320.0,
                "destroyed": False,
                "security": {"provider": "pmc", "slots": 2},
            },
        ],
        "companies": [
            {"id": "timber_union", "name": "Timber Union Group", "sector": "logging", "hq_site": "timber_hq"},
            {"id": "north_quarry_co", "name": "North Quarry Holdings", "sector": "mining", "hq_site": "north_quarry"},
        ],
        "activities": [
            {
                "id": "act-1",
                "type": "MEETING",
                "org": "syndicate",
                "x": 915.0,
                "z": 935.0,
                "eta_min": 18,
                "duration_min": 20,
                "status": "scheduled",
                "overt": False,
            },
            {
                "id": "act-2",
                "type": "RECRUITMENT",
                "org": "rebel",
                "x": 575.0,
                "z": 855.0,
                "eta_min": 8,
                "duration_min": 15,
                "status": "scheduled",
                "overt": False,
            },
        ],
        "relations": {
            "rebel:syndicate": {"state": "uneasy_ally", "visibility": "hidden", "confidence": 0.1},
            "syndicate:company": {"state": "covert_support", "visibility": "hidden", "confidence": 0.1},
            "civgov:milcom": {"state": "tense_cooperation", "visibility": "public", "confidence": 0.85},
            "civgov:rebel": {"state": "hostile", "visibility": "public", "confidence": 0.95},
            "civgov:syndicate": {"state": "hostile", "visibility": "public", "confidence": 0.65},
        },
        "player_intel": {},
        "player_observed_relations": {},
        "event_log": [],
        "cell_coverage": 0.72,
        "radio_network_health": 0.76,
        "runtime": {
            "last_heartbeat_at": None,
            "active_session_id": None,
            "active_server_id": None,
        },
        "news": {
            "public_bulletins": [],
            "processed_event_count": 0,
            "last_digest_at": None,
            "last_discord_daily_at": None,
            "discord_posted_ids": [],
        },
    }


class WorldStore:
    """Thread-safe SQLite JSON state store."""

    def __init__(self, db_path: Path) -> None:
        self.db_path = Path(db_path)
        self.db_path.parent.mkdir(parents=True, exist_ok=True)
        self._lock = threading.RLock()
        self._init_db()

    def _connect(self) -> sqlite3.Connection:
        conn = sqlite3.connect(self.db_path)
        conn.row_factory = sqlite3.Row
        return conn

    def _init_db(self) -> None:
        with self._connect() as conn:
            conn.execute(
                """
                CREATE TABLE IF NOT EXISTS world_state (
                    id INTEGER PRIMARY KEY CHECK (id = 1),
                    payload TEXT NOT NULL,
                    updated_at TEXT NOT NULL
                )
                """
            )
            conn.execute(
                """
                CREATE TABLE IF NOT EXISTS seen_reports (
                    idem_key TEXT PRIMARY KEY,
                    created_at TEXT NOT NULL
                )
                """
            )
            cur = conn.execute("SELECT payload FROM world_state WHERE id = 1")
            row = cur.fetchone()
            if not row:
                state = default_state()
                conn.execute(
                    "INSERT INTO world_state (id, payload, updated_at) VALUES (1, ?, ?)",
                    (json.dumps(state), _now_iso()),
                )
            conn.commit()

    def _load_state_unlocked(self, conn: sqlite3.Connection) -> dict[str, Any]:
        row = conn.execute("SELECT payload FROM world_state WHERE id = 1").fetchone()
        if not row:
            state = default_state()
            conn.execute(
                "INSERT INTO world_state (id, payload, updated_at) VALUES (1, ?, ?)",
                (json.dumps(state), _now_iso()),
            )
            return state
        state = json.loads(row["payload"])
        self._ensure_state_schema(state)
        return state

    def _save_state_unlocked(self, conn: sqlite3.Connection, state: dict[str, Any]) -> None:
        conn.execute(
            "UPDATE world_state SET payload = ?, updated_at = ? WHERE id = 1",
            (json.dumps(state), _now_iso()),
        )

    def _ensure_state_schema(self, state: dict[str, Any]) -> None:
        defaults = default_state()

        state.setdefault("policy", defaults["policy"])
        state.setdefault("civpop_mood", defaults["civpop_mood"])
        state.setdefault("companies", defaults["companies"])
        state.setdefault("relations", defaults["relations"])
        state.setdefault("player_intel", {})
        state.setdefault("player_observed_relations", {})
        state.setdefault("event_log", [])
        state.setdefault("cell_coverage", defaults.get("cell_coverage", 0.7))
        state.setdefault("radio_network_health", defaults.get("radio_network_health", 0.75))
        runtime = state.setdefault("runtime", {})
        for key, value in defaults["runtime"].items():
            runtime.setdefault(key, value)
        news = state.setdefault("news", {})
        for key, value in defaults["news"].items():
            news.setdefault(key, value)

        for key, value in defaults["budgets"].items():
            state.setdefault("budgets", {})
            state["budgets"].setdefault(key, value)

        for key, value in defaults["priorities"].items():
            state.setdefault("priorities", {})
            state["priorities"].setdefault(key, value)

        for actor in state.get("actors", []):
            actor.setdefault("protection", {"cpo": 0, "transport": "", "on_move": False})

    def get_state(self) -> dict[str, Any]:
        with self._lock, self._connect() as conn:
            return self._load_state_unlocked(conn)

    def get_public_state(self) -> dict[str, Any]:
        """State payload intended for player-facing strategic HUD."""
        state = self.get_state()
        return {
            "world_id": state["world_id"],
            "tick": state["tick"],
            "sim_time_minutes": state["sim_time_minutes"],
            "next_election_eta_minutes": state["next_election_eta_minutes"],
            "ruling_party": state["ruling_party"],
            "policy": state.get("policy", {}),
            "civpop_mood": state.get("civpop_mood", {}),
            "orgs": state["orgs"],
            "budgets": state["budgets"],
            "priorities": state["priorities"],
            "active_activity_count": len([a for a in state["activities"] if a["status"] == "active"]),
            "sim_mode": self.get_sim_mode(state),
            "server_live": self.is_server_live(state),
        }

    def get_public_news(self, limit: int = 20) -> dict[str, Any]:
        state = self.get_state()
        bulletins = list(state.get("news", {}).get("public_bulletins", []))[: max(1, min(limit, 50))]
        return {
            "world_id": state["world_id"],
            "sim_time_minutes": state["sim_time_minutes"],
            "sim_mode": self.get_sim_mode(state),
            "server_live": self.is_server_live(state),
            "ruling_party": state.get("ruling_party"),
            "bulletins": bulletins,
            "generated_at": _now_iso(),
        }

    def touch_session(self, session_id: str | None = None, server_id: str | None = None) -> None:
        with self._lock, self._connect() as conn:
            state = self._load_state_unlocked(conn)
            runtime = state.setdefault("runtime", {})
            runtime["last_heartbeat_at"] = _now_iso()
            if session_id:
                runtime["active_session_id"] = session_id
            if server_id:
                runtime["active_server_id"] = server_id
            self._save_state_unlocked(conn, state)
            conn.commit()

    def is_server_live(self, state: dict[str, Any] | None = None) -> bool:
        if state is None:
            state = self.get_state()
        runtime = state.get("runtime", {})
        last_raw = runtime.get("last_heartbeat_at")
        if not last_raw:
            return False
        try:
            last = datetime.fromisoformat(str(last_raw).replace("Z", "+00:00"))
            age = (datetime.now(timezone.utc) - last).total_seconds()
            return age <= SESSION_TIMEOUT_SECONDS
        except ValueError:
            return False

    def get_sim_mode(self, state: dict[str, Any] | None = None) -> str:
        return "live" if self.is_server_live(state) else "background"

    def get_admin_full_state(self) -> dict[str, Any]:
        state = self.get_state()
        state["summary"] = {
            "actor_count": len(state["actors"]),
            "site_count": len(state["hideouts"]),
            "activity_count": len(state["activities"]),
            "event_log_count": len(state["event_log"]),
            "sim_mode": self.get_sim_mode(state),
            "server_live": self.is_server_live(state),
            "news_bulletin_count": len(state.get("news", {}).get("public_bulletins", [])),
        }
        return state

    def get_economy_view(self) -> dict[str, Any]:
        state = self.get_state()
        budgets = state["budgets"]
        return {
            "budgets": budgets,
            "drivers": {
                "civ_prosperity": "peace and uninterrupted commerce raise this",
                "civgov_tax_income": "derived from civ prosperity, company output, criminal fines",
                "police_military_funding": "allocated from civgov tax + policy ratios",
                "org_purses": "rebel/syndicate/company activity outcomes alter liquidity",
            },
            "priority_bias": state["priorities"],
            "civpop_mood": state.get("civpop_mood", {}),
        }

    def get_politics_view(self) -> dict[str, Any]:
        state = self.get_state()
        return {
            "ruling_party": state["ruling_party"],
            "next_election_eta_minutes": state["next_election_eta_minutes"],
            "policy": state.get("policy", {}),
            "civpop_mood": state.get("civpop_mood", {}),
            "coup_risk": self._estimate_coup_risk(state),
        }

    def get_companies_view(self) -> dict[str, Any]:
        state = self.get_state()
        company_sites = [s for s in state["hideouts"] if s["org"] == "company"]
        illegal_backing = state["relations"].get("syndicate:company", {})
        return {
            "companies": state["companies"],
            "sites": company_sites,
            "company_purse": state["budgets"]["company_purse"],
            "syndicate_company_relation": illegal_backing,
        }

    def mark_spawned(self, session: str, spawned: list[dict[str, Any]]) -> None:
        with self._lock, self._connect() as conn:
            state = self._load_state_unlocked(conn)
            for item in spawned:
                uid = item.get("actor_uid")
                if uid is None:
                    continue
                for actor in state["actors"]:
                    if actor["uid"] == uid:
                        actor["last_spawn_session"] = session
                        actor["last_spawn_entity"] = item.get("entity_rpl")
                        actor["last_spawned_at"] = _now_iso()
                        break
            self._save_state_unlocked(conn, state)
            conn.commit()

    def tick(self) -> int:
        with self._lock, self._connect() as conn:
            state = self._load_state_unlocked(conn)
            self._tick_state(state)
            self._save_state_unlocked(conn, state)
            conn.commit()
            return state["tick"]

    def get_presence(self, x: float, z: float, radius: float) -> dict[str, Any]:
        radius_sq = radius * radius
        state = self.get_state()
        actors: list[dict[str, Any]] = []
        for actor in state["actors"]:
            if actor["state"] in {"KILLED", "CAPTURED"}:
                continue
            if _distance_sq(x, z, actor["x"], actor["z"]) <= radius_sq:
                actors.append(copy.deepcopy(actor))

        hideouts: list[dict[str, Any]] = []
        for hideout in state["hideouts"]:
            if hideout.get("destroyed"):
                continue
            if _distance_sq(x, z, hideout["x"], hideout["z"]) <= radius_sq:
                hideouts.append(copy.deepcopy(hideout))

        activities: list[dict[str, Any]] = []
        for act in state["activities"]:
            if act["status"] not in {"scheduled", "active"}:
                continue
            is_response = str(act.get("type", "")).endswith("_RESPONSE")
            if act["status"] == "scheduled" and act["eta_min"] > 20 and not is_response:
                continue
            if _distance_sq(x, z, act["x"], act["z"]) <= radius_sq:
                activities.append(copy.deepcopy(act))

        return {"actors": actors, "hideouts": hideouts, "activities": activities, "generated_at": _now_iso()}

    def get_player_intel(self, player_id: str) -> list[dict[str, Any]]:
        state = self.get_state()
        return state.get("player_intel", {}).get(player_id, [])

    def get_player_relations(self, player_id: str) -> dict[str, Any]:
        state = self.get_state()
        observed = state.get("player_observed_relations", {}).get(player_id, [])
        relations: dict[str, Any] = {}
        for key, rel in state.get("relations", {}).items():
            if key in observed or rel.get("visibility") == "public":
                relations[key] = rel
        return relations

    def observe(self, player_id: str, activity_id: str | None, actor_uid: int | None, note: str) -> list[dict[str, Any]]:
        with self._lock, self._connect() as conn:
            state = self._load_state_unlocked(conn)
            leads = self._ensure_player_intel(state, player_id)
            observed_rel = state.setdefault("player_observed_relations", {}).setdefault(player_id, [])

            if activity_id:
                act = next((a for a in state["activities"] if a["id"] == activity_id), None)
                if act:
                    leads.append(self._make_lead_from_activity(act, "OBSERVED"))
                    rel_key = f"{act['org']}:company" if act["org"] == "syndicate" else f"{act['org']}:syndicate"
                    if rel_key in state["relations"] and rel_key not in observed_rel:
                        observed_rel.append(rel_key)
            if actor_uid:
                actor = next((a for a in state["actors"] if a["uid"] == actor_uid), None)
                if actor:
                    leads.append(self._make_lead_from_actor(actor, "OBSERVED"))
                    if actor["org"] == "syndicate":
                        if "syndicate:company" in state["relations"] and "syndicate:company" not in observed_rel:
                            observed_rel.append("syndicate:company")

            if note:
                self._append_log(state, "PLAYER_OBSERVATION", "player", {"player_id": player_id, "note": note})

            self._truncate_player_intel(leads)
            self._save_state_unlocked(conn, state)
            conn.commit()
            return leads[-5:]

    def seize_phone(self, actor_uid: int, player_id: str) -> dict[str, Any]:
        with self._lock, self._connect() as conn:
            state = self._load_state_unlocked(conn)
            actor = next((a for a in state["actors"] if a["uid"] == actor_uid), None)
            if not actor:
                return {"contacts": [], "messages": [], "new_leads": []}

            contacts = []
            for contact_uid in actor.get("contacts", []):
                peer = next((a for a in state["actors"] if a["uid"] == contact_uid), None)
                if peer:
                    contacts.append({"uid": peer["uid"], "name": peer["name"], "phone": peer["phone"], "org": peer["org"]})

            messages = [
                {"outgoing": False, "peer": "unknown", "text": "Same place at dusk. Bring two armed."},
                {"outgoing": True, "peer": "handler", "text": "Copy. Route stays quiet."},
            ]

            leads = self._ensure_player_intel(state, player_id)
            new_leads = [self._make_lead_from_actor(actor, "PHONE_SEIZURE")]
            active = [a for a in state["activities"] if a["status"] in {"scheduled", "active"}]
            if active:
                new_leads.append(self._make_lead_from_activity(random.choice(active), "PHONE_SEIZURE"))
            leads.extend(new_leads)
            self._truncate_player_intel(leads)

            self._append_log(
                state,
                "PHONE_SEIZED",
                actor["org"],
                {"player_id": player_id, "actor_uid": actor_uid, "new_leads": len(new_leads)},
            )
            self._save_state_unlocked(conn, state)
            conn.commit()
            return {"contacts": contacts, "messages": messages, "new_leads": new_leads}

    def report_event(self, request: EventReportRequest) -> dict[str, Any]:
        with self._lock, self._connect() as conn:
            seen = conn.execute("SELECT idem_key FROM seen_reports WHERE idem_key = ?", (request.idem_key,)).fetchone()
            if seen:
                return {
                    "accepted": False,
                    "reason": "duplicate",
                    "org_effectiveness_delta": {},
                    "queued_intel": [],
                }

            conn.execute("INSERT INTO seen_reports (idem_key, created_at) VALUES (?, ?)", (request.idem_key, _now_iso()))
            state = self._load_state_unlocked(conn)

            delta: dict[str, float] = {}
            queued_intel: list[dict[str, Any]] = []
            accepted = True
            reason = None

            actor = None
            if request.actor_uid is not None:
                actor = next((a for a in state["actors"] if a["uid"] == request.actor_uid), None)

            if request.type in {"KILL_LEADER", "CAPTURE_LEADER", "KILL_MEMBER"} and actor:
                org = actor["org"]
                if request.type == "KILL_LEADER":
                    actor["state"] = "KILLED"
                    change = -0.12 if actor.get("is_hvt") else -0.06
                elif request.type == "CAPTURE_LEADER":
                    actor["state"] = "CAPTURED"
                    change = -0.10 if actor.get("is_hvt") else -0.05
                else:
                    actor["state"] = "KILLED"
                    change = -0.03

                if org in state["orgs"]:
                    state["orgs"][org]["effectiveness"] = _clamp(state["orgs"][org]["effectiveness"] + change, 0.0, 1.0)
                    delta[org] = change

                if org == "syndicate" and actor.get("cover_state") == "CIVILIAN" and not request.proof:
                    state["budgets"]["happiness"] = _clamp(state["budgets"]["happiness"] - 3.5, 0.0, 100.0)
                    self._append_log(
                        state,
                        "UNJUSTIFIED_FORCE",
                        "civgov",
                        {"player_id": request.player_id, "actor_uid": actor["uid"]},
                    )

                self._append_log(state, request.type, org, {"player_id": request.player_id, "actor_uid": actor["uid"]})
                queued_intel.append(self._make_lead_from_actor(actor, "AFTERMATH"))

            elif request.type == "DESTROY_SITE" and request.site_id:
                site = next((s for s in state["hideouts"] if s["id"] == request.site_id), None)
                if site and not site.get("destroyed"):
                    site["destroyed"] = True
                    org = site["org"]
                    if org in state["orgs"]:
                        state["orgs"][org]["effectiveness"] = _clamp(state["orgs"][org]["effectiveness"] - 0.08, 0.0, 1.0)
                        delta[org] = -0.08
                    self._append_log(state, "DESTROY_SITE", org, {"player_id": request.player_id, "site_id": request.site_id})
                else:
                    accepted = False
                    reason = "site_not_found_or_destroyed"

            elif request.type == "DISRUPT_ACTIVITY" and request.activity_id:
                activity = next((a for a in state["activities"] if a["id"] == request.activity_id), None)
                if activity:
                    activity["status"] = "disrupted"
                    org = activity["org"]
                    if org in state["orgs"]:
                        state["orgs"][org]["effectiveness"] = _clamp(state["orgs"][org]["effectiveness"] - 0.05, 0.0, 1.0)
                        delta[org] = -0.05
                    self._append_log(
                        state,
                        "DISRUPT_ACTIVITY",
                        org,
                        {"player_id": request.player_id, "activity_id": request.activity_id},
                    )
                else:
                    accepted = False
                    reason = "activity_not_found"

            elif request.type == "CRIMINAL_FINE":
                state["budgets"]["criminal_fines"] = _clamp(state["budgets"]["criminal_fines"] + 4.0, 0.0, 100.0)
                self._append_log(state, "CRIMINAL_FINE", "civgov", {"player_id": request.player_id})

            elif request.type in {"LOOT_PHONE", "OBSERVE_ACTIVITY", "RAID_HIDEOUT"}:
                # These event reports are valid but primarily handled by dedicated routes.
                self._append_log(state, request.type, "player", {"player_id": request.player_id})
            else:
                accepted = False
                reason = "unsupported_or_missing_target"

            self._update_budget_priority_model(state)
            self._save_state_unlocked(conn, state)
            conn.commit()
            return {
                "accepted": accepted,
                "reason": reason,
                "org_effectiveness_delta": delta,
                "queued_intel": queued_intel,
            }

    def _tick_state(self, state: dict[str, Any]) -> None:
        state["tick"] += 1
        state["sim_time_minutes"] += 1
        state["next_election_eta_minutes"] -= 1

        if state["next_election_eta_minutes"] <= 0:
            parties = ["Centralist Coalition", "Regional Reform Front", "Hardline Security Bloc", "Labor Civic Front"]
            state["ruling_party"] = random.choice(parties)
            state["next_election_eta_minutes"] = 7 * 24 * 60
            self._append_log(state, "ELECTION", "civgov", {"winner": state["ruling_party"]})

        for activity in state["activities"]:
            if activity["status"] == "scheduled":
                activity["eta_min"] -= 1
                if activity["eta_min"] <= 0:
                    activity["status"] = "active"
                    self._append_log(state, "ACTIVITY_ACTIVE", activity["org"], {"activity_id": activity["id"], "type": activity["type"]})
            elif activity["status"] == "active":
                activity["duration_min"] -= 1
                if activity["duration_min"] <= 0:
                    activity["status"] = "resolved"
                    self._append_log(state, "ACTIVITY_RESOLVED", activity["org"], {"activity_id": activity["id"], "type": activity["type"]})

        state["activities"] = [a for a in state["activities"] if a["status"] not in {"resolved", "disrupted"}]

        if state["tick"] % 5 == 0 and len(state["activities"]) < 8:
            self._schedule_activity(state)

        self._ensure_protest_activity(state)
        self._simulate_civilian_emergency_calls(state)
        self._simulate_pmc_service_requests(state)
        self._assign_vip_protection(state)
        self._update_cover_states(state)
        if state["tick"] % ECON_TICK_CADENCE == 0:
            self._update_budget_priority_model(state)
        self._update_relations(state)
        self._recover_orgs(state)
        self._process_news_pipeline(state)

    def _process_news_pipeline(self, state: dict[str, Any]) -> None:
        new_bulletins = process_news(state)
        sim_mode = self.get_sim_mode(state)
        if new_bulletins:
            post_bulletins(state, new_bulletins, sim_mode)

        digest = maybe_daily_digest(state, DISCORD_DAILY_INTERVAL_SECONDS)
        if digest:
            news = state.setdefault("news", {})
            news["last_discord_daily_at"] = _now_iso()
            maybe_daily_discord(state, digest, sim_mode)

    def _schedule_activity(self, state: dict[str, Any]) -> None:
        rebel_pool = ["RECRUITMENT", "SABOTAGE", "BOMBING", "MEETING", "ASSASSINATION"]
        syndicate_pool = [
            "MEETING",
            "WEAPONS_TRADE",
            "SMUGGLING",
            "HEIST",
            "ARMED_HANDOFF",
            "RACKETEERING",
            "ATTACK",
            "RESIST_RAID",
        ]
        gov_pool = ["RAID", "DETECTIVE_STING", "TAX_AUDIT", "PROTEST_RESPONSE"]
        roll = random.random()
        if roll < 0.4:
            org = "rebel"
            act_type = random.choice(rebel_pool)
        elif roll < 0.8:
            org = "syndicate"
            act_type = random.choice(syndicate_pool)
        else:
            org = random.choice(["civgov", "milcom"])
            act_type = random.choice(gov_pool)

        hideouts = [h for h in state["hideouts"] if h["org"] in {org, "company"} and not h.get("destroyed")]
        if hideouts:
            site = random.choice(hideouts)
            x = site["x"] + random.uniform(-60, 60)
            z = site["z"] + random.uniform(-60, 60)
        else:
            x = random.uniform(WORLD_BOUNDS["min_x"], WORLD_BOUNDS["max_x"])
            z = random.uniform(WORLD_BOUNDS["min_z"], WORLD_BOUNDS["max_z"])

        activity = {
            "id": f"act-{state['tick']}-{random.randint(10, 99)}",
            "type": act_type,
            "org": org,
            "x": _clamp(x, WORLD_BOUNDS["min_x"], WORLD_BOUNDS["max_x"]),
            "z": _clamp(z, WORLD_BOUNDS["min_z"], WORLD_BOUNDS["max_z"]),
            "eta_min": random.randint(6, 28),
            "duration_min": random.randint(8, 30),
            "status": "scheduled",
            "overt": _activity_is_overt(act_type),
        }
        state["activities"].append(activity)
        self._append_log(state, "ACTIVITY_SCHEDULED", org, {"activity_id": activity["id"], "type": activity["type"]})

    def _ensure_protest_activity(self, state: dict[str, Any]) -> None:
        budgets = state["budgets"]
        active_protests = [a for a in state["activities"] if a["status"] in {"scheduled", "active"} and a["type"] == "PROTEST_RALLY"]
        if active_protests:
            return

        # Civil protest triggers when public happiness/safety is low, often after violent pressure.
        mood = state.get("civpop_mood", {})
        low_public_order = budgets.get("happiness", 100.0) < 46.0 or mood.get("safety", 100.0) < 45.0
        rebel_active = any(a for a in state["activities"] if a["org"] == "rebel" and a["status"] in {"active", "scheduled"})
        if not low_public_order and not rebel_active:
            return

        site = next((s for s in state["hideouts"] if s["id"] == "assembly_complex"), None)
        x = site["x"] if site else random.uniform(WORLD_BOUNDS["min_x"], WORLD_BOUNDS["max_x"])
        z = site["z"] if site else random.uniform(WORLD_BOUNDS["min_z"], WORLD_BOUNDS["max_z"])
        activity = {
            "id": f"act-{state['tick']}-protest",
            "type": "PROTEST_RALLY",
            "org": "civpop",
            "x": _clamp(x + random.uniform(-80, 80), WORLD_BOUNDS["min_x"], WORLD_BOUNDS["max_x"]),
            "z": _clamp(z + random.uniform(-80, 80), WORLD_BOUNDS["min_z"], WORLD_BOUNDS["max_z"]),
            "eta_min": random.randint(4, 12),
            "duration_min": random.randint(12, 24),
            "status": "scheduled",
            "overt": True,
            "spurred_by": "rebel_clandestine_pressure" if rebel_active else "economic_grievance",
        }
        state["activities"].append(activity)
        self._append_log(
            state,
            "ACTIVITY_SCHEDULED",
            "civpop",
            {"activity_id": activity["id"], "type": activity["type"], "spurred_by": activity["spurred_by"]},
        )

    def _simulate_civilian_emergency_calls(self, state: dict[str, Any]) -> None:
        active_incidents = [
            a
            for a in state["activities"]
            if a["status"] == "active" and _activity_is_overt(a.get("type", ""))
        ]
        if not active_incidents:
            return

        coverage = _clamp(float(state.get("cell_coverage", 0.7)), 0.0, 1.0)
        safety = float(state.get("civpop_mood", {}).get("safety", 50.0))
        pressure = len(active_incidents)
        mood_multiplier = 1.0 + max(0.0, 52.0 - safety) / 120.0
        call_chance = min(0.6, (0.08 + pressure * 0.055) * coverage * mood_multiplier)
        if random.random() > call_chance:
            return

        incident = random.choice(active_incidents)
        existing = [
            a
            for a in state["activities"]
            if a.get("source_activity_id") == incident.get("id") and a["status"] in {"scheduled", "active"}
        ]
        if existing:
            return

        severity = self._incident_severity(incident)
        self._schedule_response(state, incident, severity)

    def _incident_severity(self, incident: dict[str, Any]) -> int:
        severe_types = {"BOMBING", "ASSASSINATION", "ATTACK", "RESIST_RAID"}
        high_types = {"HEIST", "ARMED_HANDOFF", "SABOTAGE"}
        incident_type = incident.get("type", "")
        if incident_type in severe_types:
            return 4
        if incident_type in high_types:
            return 3
        if _activity_is_overt(incident_type):
            return 2
        return 1

    def _supports_dispatch_comms(
        self,
        state: dict[str, Any],
        *,
        require_cell: bool = False,
        require_radio: bool = False,
    ) -> bool:
        cell = _clamp(float(state.get("cell_coverage", 0.7)), 0.0, 1.0)
        radio = _clamp(float(state.get("radio_network_health", 0.75)), 0.0, 1.0)
        if require_cell and cell < 0.25:
            return False
        if require_radio and radio < 0.25:
            return False
        return max(cell, radio) >= 0.32

    def _pretty_site_label(self, site_id: str) -> str:
        if not site_id:
            return "unknown site"
        return site_id.replace("_", " ")

    def _schedule_pmc_service_dispatch(
        self,
        state: dict[str, Any],
        *,
        reason: str,
        label: str,
        site_id: str,
        x: float,
        z: float,
        unit_count: int,
        vehicle_kind: str,
        threat_tier: int,
    ) -> bool:
        if not self._supports_dispatch_comms(state):
            return False

        existing = [
            a
            for a in state["activities"]
            if a.get("type") == "PMC_SECURITY_RESPONSE"
            and a.get("status") in {"scheduled", "active"}
            and (a.get("dispatch_context") or {}).get("reason") == reason
            and (a.get("dispatch_context") or {}).get("site_id") == site_id
        ]
        if existing:
            return False

        station = self._pick_station_for_response(state, "PMC", x, z)
        activity = {
            "id": f"resp-{state['tick']}-pmc-service-{random.randint(100, 999)}",
            "type": "PMC_SECURITY_RESPONSE",
            "org": "company",
            "x": _clamp(float(x), WORLD_BOUNDS["min_x"], WORLD_BOUNDS["max_x"]),
            "z": _clamp(float(z), WORLD_BOUNDS["min_z"], WORLD_BOUNDS["max_z"]),
            "eta_min": random.randint(1, 5),
            "duration_min": random.randint(12, 26),
            "status": "scheduled",
            "overt": True,
            "source_activity_id": "",
            "dispatch_context": {
                "reason": reason,
                "label": label,
                "site_id": site_id,
                "requires_signal": True,
                "on_call_players": True,
            },
            "responder": {
                "kind": "PMC",
                "faction": "HFB_PMC",
                "unit_count": max(1, min(8, int(unit_count))),
                "vehicle_kind": vehicle_kind,
                "threat_tier": max(1, min(5, int(threat_tier))),
                "from": {"x": station["x"], "z": station["z"]},
                "to": {"x": float(x), "z": float(z)},
            },
        }
        state["activities"].append(activity)
        self._append_log(
            state,
            "ACTIVITY_SCHEDULED",
            "company",
            {
                "activity_id": activity["id"],
                "type": activity["type"],
                "dispatch_reason": reason,
                "site_id": site_id,
            },
        )
        return True

    def _simulate_pmc_service_requests(self, state: dict[str, Any]) -> None:
        if state["tick"] % 4 != 0:
            return
        if not self._supports_dispatch_comms(state):
            return

        active_pmc_dispatches = [
            a
            for a in state["activities"]
            if a.get("status") in {"scheduled", "active"}
            and (a.get("type") == "PMC_SECURITY_RESPONSE" or (a.get("responder") or {}).get("kind") == "PMC")
        ]
        if len(active_pmc_dispatches) >= 5:
            return

        cell = _clamp(float(state.get("cell_coverage", 0.7)), 0.0, 1.0)
        radio = _clamp(float(state.get("radio_network_health", 0.75)), 0.0, 1.0)
        comms_score = max(cell, radio)
        request_chance = min(0.45, 0.12 + comms_score * 0.26)
        if random.random() > request_chance:
            return

        sites = [s for s in state["hideouts"] if not s.get("destroyed")]
        pmc_guard_sites = [s for s in sites if (s.get("security") or {}).get("provider") == "pmc"]
        if not pmc_guard_sites:
            return

        logistics_sites = [s for s in sites if s.get("kind") in {"dock", "quarry", "company_hq", "pmc_base"}]
        event_sites = [s for s in sites if s.get("kind") in {"vip_house", "company_hq", "government_hq", "pmc_base"}]
        sensitive_sites = [s for s in sites if s.get("kind") in {"vip_house", "company_hq", "government_hq", "dock", "pmc_base"}]
        if not sensitive_sites:
            sensitive_sites = pmc_guard_sites

        scenario_roll = random.random()
        if scenario_roll < 0.34:
            site = random.choice(pmc_guard_sites)
            self._schedule_pmc_service_dispatch(
                state,
                reason="guard_backup",
                label=f"{self._pretty_site_label(site.get('id', 'site'))} guard detail requested backup",
                site_id=str(site.get("id", "")),
                x=float(site.get("x", 0.0)),
                z=float(site.get("z", 0.0)),
                unit_count=3,
                vehicle_kind="pmc_gatoma",
                threat_tier=3,
            )
            return

        if scenario_roll < 0.58 and logistics_sites and float(state["budgets"].get("company_purse", 50.0)) >= 42.0:
            site = random.choice(logistics_sites)
            self._schedule_pmc_service_dispatch(
                state,
                reason="goods_transport",
                label=f"{self._pretty_site_label(site.get('id', 'site'))} requested goods transport escort",
                site_id=str(site.get("id", "")),
                x=float(site.get("x", 0.0)),
                z=float(site.get("z", 0.0)),
                unit_count=4,
                vehicle_kind="pmc_m923",
                threat_tier=2,
            )
            return

        if scenario_roll < 0.80 and event_sites:
            site = random.choice(event_sites)
            self._schedule_pmc_service_dispatch(
                state,
                reason="event_security",
                label=f"{self._pretty_site_label(site.get('id', 'site'))} requested extra event security",
                site_id=str(site.get("id", "")),
                x=float(site.get("x", 0.0)),
                z=float(site.get("z", 0.0)),
                unit_count=3,
                vehicle_kind="pmc_s105",
                threat_tier=2,
            )
            return

        active_overt = [
            a
            for a in state["activities"]
            if a.get("status") in {"scheduled", "active"} and _activity_is_overt(a.get("type", ""))
        ]
        if active_overt:
            incident = random.choice(active_overt)
            target_x = float(incident.get("x", 0.0))
            target_z = float(incident.get("z", 0.0))
            site = min(
                sensitive_sites,
                key=lambda s: _distance_sq(
                    target_x,
                    target_z,
                    float(s.get("x", 0.0)),
                    float(s.get("z", 0.0)),
                ),
            )
        else:
            site = random.choice(sensitive_sites)
            target_x = float(site.get("x", 0.0))
            target_z = float(site.get("z", 0.0))

        self._schedule_pmc_service_dispatch(
            state,
            reason="suspicious_activity",
            label=f"Suspicious activity reported near {self._pretty_site_label(site.get('id', 'site'))}",
            site_id=str(site.get("id", "")),
            x=target_x,
            z=target_z,
            unit_count=3,
            vehicle_kind="pmc_gatoma_uparmored" if random.random() < 0.35 else "pmc_gatoma",
            threat_tier=3,
        )

    def _schedule_response(self, state: dict[str, Any], incident: dict[str, Any], severity: int) -> None:
        if not self._supports_dispatch_comms(state):
            return

        incident_x = float(incident.get("x", 0.0))
        incident_z = float(incident.get("z", 0.0))
        incident_type = incident.get("type", "")
        responses: list[tuple[str, str, int, str, str]] = []

        if severity >= 4:
            responses.append(("GIGN_RESPONSE", "GIGN", 4, "gign_heavy", "civgov"))
            responses.append(("GENDARMERIE_RESPONSE", "GENDARMERIE", 3, "gendarmerie_patrol", "civgov"))
        elif severity >= 3:
            responses.append(("GENDARMERIE_RESPONSE", "GENDARMERIE", 3, "gendarmerie_patrol", "civgov"))
            responses.append(("POLICE_RESPONSE", "POLICE", 2, "police_patrol", "civgov"))
        else:
            responses.append(("POLICE_RESPONSE", "POLICE", 2, "police_patrol", "civgov"))

        if incident_type in {"BOMBING", "ASSASSINATION", "ATTACK", "RESIST_RAID"}:
            responses.append(("EMS_RESPONSE", "EMS", 2, "ambulance_uaz", "civgov"))

        if self._is_pmc_security_incident(state, incident):
            responses.append(("PMC_SECURITY_RESPONSE", "PMC", 3 if severity >= 3 else 2, "pmc_gatoma", "company"))

        existing_types = {
            a["type"]
            for a in state["activities"]
            if a.get("source_activity_id") == incident.get("id") and a["status"] in {"scheduled", "active"}
        }
        for response_type, responder_kind, unit_count, vehicle_kind, owner_org in responses:
            if response_type in existing_types:
                continue

            station = self._pick_station_for_response(state, responder_kind, incident_x, incident_z)
            threat_tier = max(1, min(5, severity + (1 if responder_kind in {"GIGN", "PMC"} else 0)))
            readable_incident = incident_type.lower().replace("_", " ")
            dispatch_label = f"{responder_kind} response to {readable_incident}"
            dispatch_reason = "incident_response"
            if responder_kind == "PMC":
                dispatch_label = f"On-call security response: {readable_incident}"
                dispatch_reason = "pmc_incident_response"

            activity = {
                "id": f"resp-{state['tick']}-{response_type.lower()}-{random.randint(100, 999)}",
                "type": response_type,
                "org": owner_org,
                "x": incident_x,
                "z": incident_z,
                "eta_min": random.randint(1, 6),
                "duration_min": random.randint(12, 28),
                "status": "scheduled",
                "overt": True,
                "source_activity_id": incident.get("id"),
                "dispatch_context": {
                    "reason": dispatch_reason,
                    "label": dispatch_label,
                    "site_id": "",
                    "requires_signal": True,
                    "on_call_players": responder_kind == "PMC",
                },
                "responder": {
                    "kind": responder_kind,
                    "faction": {
                        "POLICE": "HFB_LE",
                        "GENDARMERIE": "HFB_LE",
                        "GIGN": "HFB_LE",
                        "EMS": "HFB_CIV",
                        "PMC": "HFB_PMC",
                    }.get(responder_kind, "HFB_LE"),
                    "unit_count": unit_count,
                    "vehicle_kind": vehicle_kind,
                    "threat_tier": threat_tier,
                    "from": {"x": station["x"], "z": station["z"]},
                    "to": {"x": incident_x, "z": incident_z},
                },
            }
            state["activities"].append(activity)
            self._append_log(
                state,
                "ACTIVITY_SCHEDULED",
                owner_org,
                {"activity_id": activity["id"], "type": activity["type"], "source_activity_id": incident.get("id")},
            )

    def _pick_station_for_response(self, state: dict[str, Any], responder_kind: str, incident_x: float, incident_z: float) -> dict[str, float]:
        kind = responder_kind.upper()
        station_kinds: dict[str, set[str]] = {
            "POLICE": {"police_hq", "government_hq"},
            "GENDARMERIE": {"gendarmerie_post", "police_hq"},
            "GIGN": {"gign_base", "military_base"},
            "EMS": {"hospital"},
            "PMC": {"pmc_base", "company_hq", "quarry"},
        }
        candidates = [
            s
            for s in state["hideouts"]
            if not s.get("destroyed") and s.get("kind") in station_kinds.get(kind, set())
        ]
        if candidates:
            station = random.choice(candidates)
            return {"x": float(station["x"]), "z": float(station["z"])}
        return {"x": incident_x, "z": incident_z}

    def _is_pmc_security_incident(self, state: dict[str, Any], incident: dict[str, Any]) -> bool:
        if incident.get("org") == "company":
            return True

        incident_x = float(incident.get("x", 0.0))
        incident_z = float(incident.get("z", 0.0))
        for site in state["hideouts"]:
            if site.get("destroyed"):
                continue
            security = site.get("security") or {}
            if security.get("provider") != "pmc":
                continue
            if _distance_sq(incident_x, incident_z, float(site.get("x", 0.0)), float(site.get("z", 0.0))) <= 420.0 * 420.0:
                return True

        for actor in state["actors"]:
            if not actor.get("is_hvt"):
                continue
            if actor.get("org") not in {"company", "civgov", "press"}:
                continue
            if _distance_sq(incident_x, incident_z, float(actor.get("x", 0.0)), float(actor.get("z", 0.0))) <= 360.0 * 360.0:
                return True
        return False

    def _assign_vip_protection(self, state: dict[str, Any]) -> None:
        if state["tick"] % 5 != 0:
            return

        active_violent = [
            a
            for a in state["activities"]
            if a["status"] in {"scheduled", "active"} and _activity_is_overt(a.get("type", ""))
        ]
        for actor in state["actors"]:
            protection = actor.setdefault("protection", {"cpo": 0, "transport": "", "on_move": False})
            if actor.get("state") in {"CAPTURED", "KILLED"}:
                protection.update({"cpo": 0, "transport": "", "on_move": False})
                continue

            if not actor.get("is_hvt"):
                protection.update({"cpo": 0, "transport": "", "on_move": False})
                continue

            pressure = 0
            for incident in active_violent:
                if _distance_sq(float(actor["x"]), float(actor["z"]), float(incident["x"]), float(incident["z"])) <= 500.0 * 500.0:
                    pressure += self._incident_severity(incident)
            pressure = max(1, min(5, pressure))

            if actor.get("org") == "syndicate":
                protection["cpo"] = 0
                protection["transport"] = "syndicate_s105_uparmored" if pressure >= 3 else "syndicate_s105"
                protection["on_move"] = random.random() < 0.45
                continue

            if actor.get("org") in {"company", "civgov", "press"}:
                cpo = 2 if pressure >= 4 else 1 if pressure >= 2 else 0
                if cpo < 2 and random.random() < 0.2:
                    cpo += 1
                transport = ""
                if pressure >= 3:
                    transport = "pmc_s105_uparmored"
                elif random.random() < 0.6:
                    transport = "pmc_s105"
                protection["cpo"] = cpo
                protection["transport"] = transport
                protection["on_move"] = bool(transport) and random.random() < 0.5
                continue

            protection["cpo"] = 0
            protection["transport"] = ""
            protection["on_move"] = False

    def _update_cover_states(self, state: dict[str, Any]) -> None:
        for actor in state["actors"]:
            if actor["org"] == "syndicate":
                actor["cover_state"] = "CIVILIAN"

        overt_syndicate = [
            a
            for a in state["activities"]
            if a["org"] == "syndicate" and a["status"] in {"active", "scheduled"} and a["overt"]
        ]
        if not overt_syndicate:
            return

        syndicate_actors = [a for a in state["actors"] if a["org"] == "syndicate" and a["state"] == "AT_LARGE"]
        random.shuffle(syndicate_actors)
        count = min(len(syndicate_actors), max(1, len(overt_syndicate)))
        for actor in syndicate_actors[:count]:
            actor["cover_state"] = "OVERT"

    def _recover_orgs(self, state: dict[str, Any]) -> None:
        for org_name, org_data in state["orgs"].items():
            purse_key = f"{org_name}_purse"
            purse = state["budgets"].get(purse_key, 50.0)
            active_pressure = len([a for a in state["activities"] if a["org"] == org_name and a["status"] == "active"])
            civ_happiness = state["budgets"].get("happiness", 50.0)
            base_recovery = 0.0015
            purse_bonus = (purse - 50.0) / 50000.0
            happiness_bonus = (civ_happiness - 50.0) / 60000.0
            pressure_penalty = active_pressure * 0.0016
            recovery = base_recovery + purse_bonus + happiness_bonus - pressure_penalty
            recovery = _clamp(recovery, -0.0035, 0.0035)
            org_data["effectiveness"] = _clamp(org_data["effectiveness"] + recovery, 0.0, 1.0)

    def _update_budget_priority_model(self, state: dict[str, Any]) -> None:
        budgets = state["budgets"]
        active = [a for a in state["activities"] if a["status"] == "active"]
        violent = [a for a in active if a["type"] in {"BOMBING", "ASSASSINATION", "ATTACK", "RESIST_RAID", "HEIST", "SABOTAGE"}]
        protest = [a for a in active if a["type"] in {"PROTEST_RALLY", "PROTEST_RESPONSE"}]
        business_disruption = len(violent) + (0.6 * len(protest))

        peace_bonus = max(0.0, 1.0 - (business_disruption * 0.22))
        prosperity_target = _clamp(62.0 + (peace_bonus * 18.0) - (business_disruption * 7.0), 15.0, 88.0)
        budgets["civ_prosperity"] = _clamp(_mean_revert(budgets["civ_prosperity"], prosperity_target, 0.08), 0.0, 100.0)
        company_target = _clamp(58.0 + (budgets["civ_prosperity"] * 0.18) - (business_disruption * 4.8), 10.0, 92.0)
        budgets["company_purse"] = _clamp(_mean_revert(budgets["company_purse"], company_target, 0.1), 0.0, 100.0)

        tax_from_civ = budgets["civ_prosperity"] * 0.52
        tax_from_company = budgets["company_purse"] * 0.27
        tax_from_fines = budgets["criminal_fines"] * 0.21
        budgets["civgov_tax_income"] = _clamp((tax_from_civ + tax_from_company + tax_from_fines) / 1.6, 0.0, 100.0)

        policy = state.get("policy", {})
        police_ratio = _clamp(policy.get("police_budget_ratio", 0.46), 0.25, 0.75)
        defense_ratio = _clamp(policy.get("defense_budget_ratio", 0.54), 0.25, 0.75)
        ratio_norm = max(0.01, police_ratio + defense_ratio)
        police_ratio = police_ratio / ratio_norm
        defense_ratio = defense_ratio / ratio_norm
        budgets["police_budget"] = _clamp((budgets["civgov_tax_income"] * police_ratio) + (budgets["criminal_fines"] * 0.06), 0.0, 100.0)
        budgets["military_budget"] = _clamp((budgets["civgov_tax_income"] * defense_ratio), 0.0, 100.0)

        rebel_active = len([a for a in active if a["org"] == "rebel"])
        syndicate_active = len([a for a in active if a["org"] == "syndicate"])
        rebel_target = _clamp(45.0 + (rebel_active * 5.0) - (budgets["police_budget"] * 0.22), 8.0, 78.0)
        synd_target = _clamp(50.0 + (syndicate_active * 4.5) - (budgets["police_budget"] * 0.15), 10.0, 84.0)
        budgets["rebel_purse"] = _clamp(_mean_revert(budgets["rebel_purse"], rebel_target, 0.12), 0.0, 100.0)
        budgets["syndicate_purse"] = _clamp(_mean_revert(budgets["syndicate_purse"], synd_target, 0.12), 0.0, 100.0)
        budgets["happiness"] = _clamp(
            (budgets["civ_prosperity"] * 0.6) + (budgets["police_budget"] * 0.2) + (budgets["military_budget"] * 0.1) - (business_disruption * 1.5),
            0.0,
            100.0,
        )

        mood = state.setdefault("civpop_mood", {})
        mood["safety"] = _clamp((budgets["police_budget"] * 0.55) - (len(violent) * 3.2) + 42.0, 0.0, 100.0)
        mood["stability"] = _clamp((budgets["military_budget"] * 0.35) + (budgets["happiness"] * 0.35), 0.0, 100.0)
        mood["income"] = _clamp((budgets["civ_prosperity"] * 0.8) + (budgets["company_purse"] * 0.1), 0.0, 100.0)
        mood["comfort"] = _clamp((mood["stability"] * 0.45) + (mood["income"] * 0.35), 0.0, 100.0)

        state["orgs"]["rebel"]["purse"] = budgets["rebel_purse"]
        state["orgs"]["syndicate"]["purse"] = budgets["syndicate_purse"]
        state["orgs"]["rebel"]["desperation"] = _clamp(100.0 - budgets["rebel_purse"], 0.0, 100.0)
        state["orgs"]["syndicate"]["wealth"] = budgets["syndicate_purse"]

        priorities = state["priorities"]
        priorities["civgov"] = "stability_enforcement" if budgets["happiness"] < 50 else "economic_growth"
        priorities["milcom"] = "internal_security" if budgets["military_budget"] >= budgets["police_budget"] else "support_policing"
        priorities["rebel"] = "recruitment_and_disruption" if budgets["rebel_purse"] < 42 else "targeted_attacks"
        priorities["syndicate"] = "covert_profit" if budgets["syndicate_purse"] > 58 else "high_risk_heists"
        priorities["companies"] = "protect_operations" if budgets["company_purse"] < 50 else "expand_extraction"

    def _update_relations(self, state: dict[str, Any]) -> None:
        budgets = state["budgets"]
        relations = state["relations"]
        rebel_synd = relations.get("rebel:syndicate")
        if rebel_synd:
            if budgets["rebel_purse"] < 35 and budgets["syndicate_purse"] > 55:
                rebel_synd["state"] = "transactional_ally"
                rebel_synd["confidence"] = _clamp(rebel_synd.get("confidence", 0.1) + 0.02, 0.0, 1.0)
            elif budgets["rebel_purse"] > 65 and budgets["syndicate_purse"] > 65:
                rebel_synd["state"] = "territorial_friction"
                rebel_synd["confidence"] = _clamp(rebel_synd.get("confidence", 0.1) + 0.01, 0.0, 1.0)
            else:
                rebel_synd["state"] = "uneasy_ally"
                rebel_synd["confidence"] = _clamp(rebel_synd.get("confidence", 0.1) + 0.005, 0.0, 1.0)

        synd_company = relations.get("syndicate:company")
        if synd_company:
            if budgets["company_purse"] < 45 or budgets["syndicate_purse"] > 70:
                synd_company["state"] = "covert_support"
            elif budgets["happiness"] < 40:
                synd_company["state"] = "overtly_compromised"
                synd_company["visibility"] = "suspected"
            else:
                synd_company["state"] = "arms_length"
            synd_company["confidence"] = _clamp(synd_company.get("confidence", 0.1) + 0.006, 0.0, 1.0)

        civ_mil = relations.get("civgov:milcom")
        if civ_mil:
            coup_risk = self._estimate_coup_risk(state)
            if coup_risk > 0.62:
                civ_mil["state"] = "fracturing"
            elif coup_risk > 0.4:
                civ_mil["state"] = "tense_cooperation"
            else:
                civ_mil["state"] = "aligned"
            civ_mil["confidence"] = _clamp(0.55 + coup_risk * 0.4, 0.0, 1.0)

    def _estimate_coup_risk(self, state: dict[str, Any]) -> float:
        budgets = state["budgets"]
        mood = state.get("civpop_mood", {})
        military_edge = max(0.0, budgets["military_budget"] - budgets["police_budget"])
        low_happiness = max(0.0, 55.0 - budgets["happiness"])
        low_stability = max(0.0, 50.0 - mood.get("stability", 50.0))
        risk = (military_edge * 0.01) + (low_happiness * 0.012) + (low_stability * 0.01)
        return _clamp(risk, 0.0, 1.0)

    def _ensure_player_intel(self, state: dict[str, Any], player_id: str) -> list[dict[str, Any]]:
        intel = state.setdefault("player_intel", {})
        if player_id not in intel:
            intel[player_id] = []
        return intel[player_id]

    def _truncate_player_intel(self, leads: list[dict[str, Any]]) -> None:
        if len(leads) > 80:
            del leads[:-80]

    def _make_lead_from_actor(self, actor: dict[str, Any], source: str) -> dict[str, Any]:
        reliability = round(random.uniform(0.45, 0.9), 2)
        misleading = random.random() < 0.18
        hinted_x = actor["x"] + random.uniform(-120, 120)
        hinted_z = actor["z"] + random.uniform(-120, 120)
        if misleading:
            hinted_x = random.uniform(WORLD_BOUNDS["min_x"], WORLD_BOUNDS["max_x"])
            hinted_z = random.uniform(WORLD_BOUNDS["min_z"], WORLD_BOUNDS["max_z"])
        return {
            "id": f"lead-{actor['uid']}-{random.randint(1000, 9999)}",
            "label": f"{actor['role']} lead: {actor['name']}",
            "ref_type": "actor",
            "ref_uid": actor["uid"],
            "hinted_x": round(hinted_x, 1),
            "hinted_z": round(hinted_z, 1),
            "accuracy_m": random.randint(80, 420),
            "reliability": reliability,
            "misleading": misleading,
            "source_tag": source,
            "created_at": _now_iso(),
        }

    def _make_lead_from_activity(self, activity: dict[str, Any], source: str) -> dict[str, Any]:
        reliability = round(random.uniform(0.4, 0.88), 2)
        misleading = random.random() < 0.22
        hinted_x = activity["x"] + random.uniform(-160, 160)
        hinted_z = activity["z"] + random.uniform(-160, 160)
        if misleading:
            hinted_x = random.uniform(WORLD_BOUNDS["min_x"], WORLD_BOUNDS["max_x"])
            hinted_z = random.uniform(WORLD_BOUNDS["min_z"], WORLD_BOUNDS["max_z"])
        return {
            "id": f"lead-{activity['id']}-{random.randint(1000, 9999)}",
            "label": f"{activity['org']} {activity['type'].lower().replace('_', ' ')}",
            "ref_type": "activity",
            "ref_uid": activity["id"],
            "hinted_x": round(hinted_x, 1),
            "hinted_z": round(hinted_z, 1),
            "accuracy_m": random.randint(120, 500),
            "reliability": reliability,
            "misleading": misleading,
            "source_tag": source,
            "created_at": _now_iso(),
        }

    def _append_log(self, state: dict[str, Any], event_type: str, faction: str, details: dict[str, Any]) -> None:
        log = state.setdefault("event_log", [])
        log.append(
            {
                "ts": _now_iso(),
                "event_type": event_type,
                "faction": faction,
                "details": details,
            }
        )
        if len(log) > MAX_EVENT_LOG:
            del log[:-MAX_EVENT_LOG]

