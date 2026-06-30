"""FastAPI app for HCIOpsB world simulation."""

from __future__ import annotations

import json
import os
from contextlib import asynccontextmanager
from pathlib import Path

from fastapi import Depends, FastAPI, HTTPException, Query, Request
from fastapi.responses import FileResponse
from fastapi.staticfiles import StaticFiles
from pydantic import ValidationError

from app.auth import require_token
from app.models import (
    BasicOkResponse,
    EventReportRequest,
    EventReportResponse,
    ObserveRequest,
    PresenceResponse,
    SeizedPhoneRequest,
    SessionStartRequest,
    SessionStartResponse,
    SpawnedRequest,
)
from app.sim import WorldSimTicker
from app.store import WorldStore


APP_DIR = Path(__file__).resolve().parent
SERVICE_ROOT = APP_DIR.parent
WEB_DIR = SERVICE_ROOT / "web"
DATA_DIR = SERVICE_ROOT / "data"
DB_PATH = Path(os.getenv("WORLDSIM_DB_PATH", DATA_DIR / "worldsim.db"))
TICK_SECONDS = float(os.getenv("WORLDSIM_TICK_SECONDS", "1.0"))
TICK_SECONDS_IDLE = float(os.getenv("WORLDSIM_TICK_SECONDS_IDLE", "4.0"))

store = WorldStore(DB_PATH)
ticker = WorldSimTicker(
    store=store,
    live_tick_seconds=TICK_SECONDS,
    idle_tick_seconds=TICK_SECONDS_IDLE,
)

@asynccontextmanager
async def lifespan(_: FastAPI):
    await ticker.start()
    try:
        yield
    finally:
        await ticker.stop()


app = FastAPI(title="HCIOpsB WorldSim", version="0.1.0", lifespan=lifespan)
app.mount("/worldsim/static", StaticFiles(directory=str(WEB_DIR)), name="worldsim_static")


@app.get("/health")
def health() -> dict:
    state = store.get_public_state()
    return {
        "status": "ok",
        "world_id": state["world_id"],
        "tick": state["tick"],
        "sim_time_minutes": state["sim_time_minutes"],
        "actors": state["active_activity_count"],
        "sim_mode": state.get("sim_mode"),
        "server_live": state.get("server_live"),
    }


@app.get("/v1/worldsim/health")
def worldsim_health(_: None = Depends(require_token)) -> dict:
    state = store.get_public_state()
    full = store.get_admin_full_state()
    return {
        "status": "ok",
        "world_id": state["world_id"],
        "tick": state["tick"],
        "sim_time_minutes": state["sim_time_minutes"],
        "next_election_eta_minutes": state["next_election_eta_minutes"],
        "orgs": state["orgs"],
        "actors": full["summary"]["actor_count"],
        "activities": full["summary"]["activity_count"],
    }


@app.post("/v1/worldsim/session/start", response_model=SessionStartResponse)
def session_start(body: SessionStartRequest, _: None = Depends(require_token)) -> SessionStartResponse:
    store.touch_session(session_id=body.server_id, server_id=body.server_id)
    state = store.get_public_state()
    return SessionStartResponse(
        world_id=state["world_id"],
        sim_time_minutes=state["sim_time_minutes"],
        orgs=state["orgs"],
        next_election_eta_minutes=state["next_election_eta_minutes"],
        sim_mode=state.get("sim_mode", "background"),
        server_live=bool(state.get("server_live")),
    )


@app.get("/v1/worldsim/presence", response_model=PresenceResponse)
def presence(
    x: float = Query(...),
    z: float = Query(...),
    radius: float = Query(500.0, gt=10.0, le=3000.0),
    session: str | None = Query(None),
    _: None = Depends(require_token),
) -> PresenceResponse:
    if session:
        store.touch_session(session_id=session)
    payload = store.get_presence(x=x, z=z, radius=radius)
    return PresenceResponse(**payload)


@app.post("/v1/worldsim/events/report", response_model=EventReportResponse)
async def report_event(request: Request, _: None = Depends(require_token)) -> EventReportResponse:
    payload: dict = {}
    content_type = request.headers.get("content-type", "").lower()

    if "application/json" in content_type:
        payload = await request.json()
    else:
        raw = (await request.body()).decode("utf-8", errors="ignore").strip()
        if raw:
            try:
                payload = json.loads(raw)
            except Exception:
                payload = {}

    if not payload:
        q = request.query_params
        payload = {
            "idem_key": q.get("idem_key"),
            "type": q.get("type"),
            "actor_uid": int(q["actor_uid"]) if q.get("actor_uid") else None,
            "site_id": q.get("site_id"),
            "activity_id": q.get("activity_id"),
            "player_id": q.get("player_id"),
            "x": float(q["x"]) if q.get("x") else None,
            "z": float(q["z"]) if q.get("z") else None,
            "proof": (q.get("proof", "false").lower() in {"1", "true", "yes"}),
            "details": {},
        }

    try:
        body = EventReportRequest.model_validate(payload)
    except ValidationError as exc:
        raise HTTPException(status_code=422, detail=exc.errors()) from exc

    result = store.report_event(body)
    return EventReportResponse(**result)


@app.post("/v1/worldsim/intel/seized-phone")
def seized_phone(body: SeizedPhoneRequest, _: None = Depends(require_token)) -> dict:
    return store.seize_phone(actor_uid=body.actor_uid, player_id=body.player_id)


@app.post("/v1/worldsim/intel/observe")
def observe(body: ObserveRequest, _: None = Depends(require_token)) -> dict:
    leads = store.observe(
        player_id=body.player_id,
        activity_id=body.activity_id,
        actor_uid=body.actor_uid,
        note=body.note,
    )
    return {"ok": True, "new_leads": leads}


@app.get("/v1/worldsim/intel")
def intel(player_id: str, _: None = Depends(require_token)) -> dict:
    return {"player_id": player_id, "leads": store.get_player_intel(player_id)}


@app.get("/v1/worldsim/relations")
def relations(investigated_by: str, _: None = Depends(require_token)) -> dict:
    return {"investigated_by": investigated_by, "relations": store.get_player_relations(investigated_by)}


@app.get("/v1/worldsim/state")
def strategic_state(session: str | None = None, _: None = Depends(require_token)) -> dict:
    if session:
        store.touch_session(session_id=session)
    return store.get_public_state()


@app.get("/v1/worldsim/news/public")
def public_news(limit: int = Query(20, ge=1, le=50)) -> dict:
    return store.get_public_news(limit=limit)


@app.get("/v1/worldsim/economy")
def economy(_: None = Depends(require_token)) -> dict:
    return store.get_economy_view()


@app.get("/v1/worldsim/politics")
def politics(_: None = Depends(require_token)) -> dict:
    return store.get_politics_view()


@app.get("/v1/worldsim/companies")
def companies(_: None = Depends(require_token)) -> dict:
    return store.get_companies_view()


@app.post("/v1/worldsim/spawned", response_model=BasicOkResponse)
def spawned(body: SpawnedRequest, _: None = Depends(require_token)) -> BasicOkResponse:
    store.mark_spawned(session=body.session, spawned=body.spawned)
    return BasicOkResponse(ok=True)


@app.get("/v1/worldsim/admin/full")
def admin_full(_: None = Depends(require_token)) -> dict:
    return store.get_admin_full_state()


@app.get("/worldsim")
def dashboard_page() -> FileResponse:
    return FileResponse(WEB_DIR / "worldsim.html")


@app.get("/worldsim/news")
def public_news_page() -> FileResponse:
    return FileResponse(WEB_DIR / "worthy-news.html")

