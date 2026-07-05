"""Pydantic models for the worldsim API."""

from __future__ import annotations

from typing import Any, Literal

from pydantic import BaseModel, Field


EventType = Literal[
    "KILL_LEADER",
    "CAPTURE_LEADER",
    "KILL_MEMBER",
    "RAID_HIDEOUT",
    "DESTROY_SITE",
    "DISRUPT_ACTIVITY",
    "LOOT_PHONE",
    "OBSERVE_ACTIVITY",
    "CRIMINAL_FINE",
]


class SessionStartRequest(BaseModel):
    mission_id: str
    map_id: str = "worthy_islands"
    server_id: str = "hciopsb-dedicated"


class SessionStartResponse(BaseModel):
    world_id: str
    sim_time_minutes: int
    orgs: dict[str, Any]
    next_election_eta_minutes: int
    sim_mode: str = "background"
    server_live: bool = False


class PresenceResponse(BaseModel):
    actors: list[dict[str, Any]] = Field(default_factory=list)
    hideouts: list[dict[str, Any]] = Field(default_factory=list)
    activities: list[dict[str, Any]] = Field(default_factory=list)
    generated_at: str


class EventReportRequest(BaseModel):
    idem_key: str = Field(min_length=4)
    type: EventType
    actor_uid: int | None = None
    site_id: str | None = None
    activity_id: str | None = None
    player_id: str
    x: float
    z: float
    proof: bool = False
    details: dict[str, Any] = Field(default_factory=dict)


class EventReportResponse(BaseModel):
    accepted: bool
    reason: str | None = None
    org_effectiveness_delta: dict[str, float] = Field(default_factory=dict)
    queued_intel: list[dict[str, Any]] = Field(default_factory=list)


class SeizedPhoneRequest(BaseModel):
    actor_uid: int
    player_id: str


class ObserveRequest(BaseModel):
    player_id: str
    activity_id: str | None = None
    actor_uid: int | None = None
    note: str = ""


class SpawnedRequest(BaseModel):
    session: str
    spawned: list[dict[str, Any]] = Field(default_factory=list)


class BasicOkResponse(BaseModel):
    ok: bool = True

