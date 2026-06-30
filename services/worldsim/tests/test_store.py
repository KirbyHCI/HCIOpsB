from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from app.models import EventReportRequest
from app.store import WorldStore


def test_store_boot_and_tick(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    state_before = store.get_state()
    tick_before = state_before["tick"]
    prosperity_before = state_before["budgets"]["civ_prosperity"]

    store.tick()
    state_after = store.get_state()

    assert state_after["tick"] == tick_before + 1
    assert 0.0 <= state_after["budgets"]["civ_prosperity"] <= 100.0
    assert 0.0 <= state_after["budgets"]["happiness"] <= 100.0
    assert state_after["budgets"]["civ_prosperity"] != prosperity_before or state_after["tick"] > tick_before


def test_event_report_idempotency(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    req = EventReportRequest(
        idem_key="abc-1234",
        type="CRIMINAL_FINE",
        player_id="p1",
        x=1000.0,
        z=1000.0,
        proof=False,
    )
    first = store.report_event(req)
    second = store.report_event(req)

    assert first["accepted"] is True
    assert second["accepted"] is False
    assert second["reason"] == "duplicate"


def test_view_projections(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    store.tick()

    economy = store.get_economy_view()
    politics = store.get_politics_view()
    companies = store.get_companies_view()

    assert "budgets" in economy and "drivers" in economy
    assert "ruling_party" in politics and "coup_risk" in politics
    assert "companies" in companies and "company_purse" in companies


def test_budget_equilibrium_bounds(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    for _ in range(360):
        store.tick()

    state = store.get_state()
    budgets = state["budgets"]
    rebel_eff = state["orgs"]["rebel"]["effectiveness"]
    synd_eff = state["orgs"]["syndicate"]["effectiveness"]

    assert 8.0 <= budgets["civ_prosperity"] <= 95.0
    assert 5.0 <= budgets["happiness"] <= 95.0
    assert 5.0 <= budgets["rebel_purse"] <= 90.0
    assert 5.0 <= budgets["syndicate_purse"] <= 92.0
    assert 0.0 <= rebel_eff <= 1.0
    assert 0.0 <= synd_eff <= 1.0


def test_response_activity_not_dropped_from_presence(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    with store._lock, store._connect() as conn:
        state = store._load_state_unlocked(conn)
        state["activities"].append(
            {
                "id": "resp-test-1",
                "type": "POLICE_RESPONSE",
                "org": "civgov",
                "x": 1500.0,
                "z": 700.0,
                "eta_min": 45,
                "duration_min": 20,
                "status": "scheduled",
                "overt": True,
                "responder": {
                    "kind": "POLICE",
                    "faction": "HFB_LE",
                    "unit_count": 2,
                    "vehicle_kind": "police_patrol",
                    "threat_tier": 2,
                    "from": {"x": 1540.0, "z": 710.0},
                    "to": {"x": 1500.0, "z": 700.0},
                },
            }
        )
        store._save_state_unlocked(conn, state)
        conn.commit()

    presence = store.get_presence(x=1500.0, z=700.0, radius=1500.0)
    assert any(a["type"] == "POLICE_RESPONSE" for a in presence["activities"])


def test_vip_protection_metadata_is_generated(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    for _ in range(5):
        store.tick()

    state = store.get_state()
    vip = next(a for a in state["actors"] if a["uid"] == 4001)
    protection = vip.get("protection", {})

    assert "cpo" in protection
    assert "transport" in protection
    assert "on_move" in protection


def test_pmc_service_dispatch_contains_oncall_context(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    with store._lock, store._connect() as conn:
        state = store._load_state_unlocked(conn)
        site = next(s for s in state["hideouts"] if s["id"] == "timber_hq")
        created = store._schedule_pmc_service_dispatch(
            state,
            reason="goods_transport",
            label="timber hq requested goods transport escort",
            site_id=site["id"],
            x=float(site["x"]),
            z=float(site["z"]),
            unit_count=4,
            vehicle_kind="pmc_m923",
            threat_tier=2,
        )
        store._save_state_unlocked(conn, state)
        conn.commit()

    assert created is True
    state = store.get_state()
    activity = next(a for a in state["activities"] if a["id"].startswith("resp-") and a["type"] == "PMC_SECURITY_RESPONSE")
    context = activity.get("dispatch_context", {})
    assert context.get("reason") == "goods_transport"
    assert context.get("on_call_players") is True
    assert context.get("requires_signal") is True
    assert activity["responder"]["vehicle_kind"] == "pmc_m923"


def test_pmc_service_dispatch_requires_comms(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    with store._lock, store._connect() as conn:
        state = store._load_state_unlocked(conn)
        state["cell_coverage"] = 0.0
        state["radio_network_health"] = 0.0
        site = next(s for s in state["hideouts"] if s["id"] == "timber_hq")
        created = store._schedule_pmc_service_dispatch(
            state,
            reason="guard_backup",
            label="timber hq guard detail requested backup",
            site_id=site["id"],
            x=float(site["x"]),
            z=float(site["z"]),
            unit_count=3,
            vehicle_kind="pmc_gatoma",
            threat_tier=3,
        )

    assert created is False


def test_session_heartbeat_and_sim_mode(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    assert store.get_sim_mode() == "background"
    assert store.is_server_live() is False

    store.touch_session(session_id="sess-1", server_id="dedicated-1")
    assert store.is_server_live() is True
    assert store.get_sim_mode() == "live"

    public = store.get_public_state()
    assert public["server_live"] is True
    assert public["sim_mode"] == "live"


def test_news_pipeline_from_election(tmp_path: Path) -> None:
    store = WorldStore(tmp_path / "worldsim.db")
    state = store.get_state()
    state["next_election_eta_minutes"] = 0
    with store._lock, store._connect() as conn:
        loaded = store._load_state_unlocked(conn)
        loaded["next_election_eta_minutes"] = 0
        store._tick_state(loaded)
        store._save_state_unlocked(conn, loaded)
        conn.commit()

    news = store.get_public_news(limit=5)
    assert news["bulletins"]
    assert any("election" in b["headline"].lower() or b.get("event_type") == "ELECTION" for b in news["bulletins"])
