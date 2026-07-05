"""In-character news bulletins from WorldSim events (KWEO / island wire)."""

from __future__ import annotations

import random
from datetime import datetime, timezone
from typing import Any

MAJOR_EVENT_TYPES = {
    "ELECTION",
    "ACTIVITY_ACTIVE",
    "ACTIVITY_SCHEDULED",
    "PROTEST_SCHEDULED",
    "UNJUSTIFIED_FORCE",
    "KILL_LEADER",
    "CAPTURE_LEADER",
    "DESTROY_SITE",
    "DISRUPT_ACTIVITY",
    "PMC_SERVICE_DISPATCH",
    "CIVILIAN_EMERGENCY",
}

EVENT_HEADLINES: dict[str, str] = {
    "ELECTION": "Island election returns new ruling coalition",
    "ACTIVITY_ACTIVE": "Security alert: organized activity reported",
    "ACTIVITY_SCHEDULED": "Analysts flag rising movement on Worthy Islands",
    "PROTEST_SCHEDULED": "Civil assembly planned near central district",
    "UNJUSTIFIED_FORCE": "Civilian watchdogs question use of force",
    "KILL_LEADER": "High-value figure reported killed in field incident",
    "CAPTURE_LEADER": "Senior operative taken into custody",
    "DESTROY_SITE": "Industrial site damaged in overnight incident",
    "DISRUPT_ACTIVITY": "Security contractors disrupt criminal operation",
    "PMC_SERVICE_DISPATCH": "Private security units responding to service call",
    "CIVILIAN_EMERGENCY": "Emergency services mobilized after civilian distress call",
}


def _sim_day(sim_time_minutes: int) -> int:
    return max(1, sim_time_minutes // (24 * 60) + 1)


def _sim_hour(sim_time_minutes: int) -> int:
    return (sim_time_minutes // 60) % 24


def _format_activity_body(event_type: str, details: dict[str, Any], faction: str) -> str:
    act_type = str(details.get("type", details.get("activity_type", "unknown"))).replace("_", " ").lower()
    org = faction.replace("_", " ").title() if faction else "local sources"
    if event_type == "ELECTION":
        winner = details.get("winner", "a new coalition")
        return (
            f"KWEO — Electoral authorities on Worthy Islands have certified results favoring {winner}. "
            "Business leaders and civic groups are watching policy signals on security spending and tax relief."
        )
    if event_type == "PROTEST_SCHEDULED" or details.get("type") == "PROTEST_RALLY":
        spur = details.get("spurred_by", "public grievance").replace("_", " ")
        return (
            f"KWEO — Organizers expect a public rally citing {spur}. "
            "Police liaison units ask commuters to avoid the assembly complex corridor until the situation stabilizes."
        )
    if event_type == "PMC_SERVICE_DISPATCH":
        reason = str(details.get("dispatch_reason", "security request")).replace("_", " ")
        return (
            f"KWEO — HitCorp field desks confirm a {reason} dispatch. "
            "Contract security assets are staging from established PMC corridors on the island."
        )
    if event_type == "CIVILIAN_EMERGENCY":
        return (
            "KWEO — Multiple callers reported a distress incident with radio coverage in the affected grid. "
            "Gendarmerie and EMS channels show concurrent response traffic."
        )
    if event_type in {"KILL_LEADER", "CAPTURE_LEADER", "DESTROY_SITE", "DISRUPT_ACTIVITY"}:
        return (
            f"KWEO — {org} networks are reacting to a confirmed {act_type or 'security'} incident. "
            "HitCorp analysts rate the event as materially significant for island stability."
        )
    return (
        f"KWEO — Sources report {act_type or 'suspicious activity'} linked to {org}. "
        "Island residents are advised to monitor official channels for updates."
    )


def event_to_bulletin(state: dict[str, Any], event: dict[str, Any]) -> dict[str, Any] | None:
    event_type = str(event.get("event_type", ""))
    details = event.get("details") or {}

    if event_type == "ACTIVITY_SCHEDULED":
        if details.get("type") == "PROTEST_RALLY":
            event_type = "PROTEST_SCHEDULED"
        elif random.random() > 0.12:
            return None

    if event_type not in MAJOR_EVENT_TYPES:
        return None

    headline = EVENT_HEADLINES.get(event_type, "Worthy Islands security update")
    body = _format_activity_body(event_type, details, str(event.get("faction", "")))
    sim_min = int(state.get("sim_time_minutes", 0))
    ts = event.get("ts") or datetime.now(timezone.utc).isoformat()
    bulletin_id = f"news-{state.get('tick', 0)}-{event_type}-{random.randint(1000, 9999)}"
    category = "breaking" if event_type in {
        "KILL_LEADER", "CAPTURE_LEADER", "DESTROY_SITE", "UNJUSTIFIED_FORCE", "CIVILIAN_EMERGENCY"
    } else "regional"

    return {
        "id": bulletin_id,
        "published_at": ts,
        "sim_day": _sim_day(sim_min),
        "sim_hour": _sim_hour(sim_min),
        "headline": headline,
        "body": body,
        "category": category,
        "source": "KWEO",
        "event_type": event_type,
    }


def compose_daily_digest(state: dict[str, Any], bulletins: list[dict[str, Any]]) -> dict[str, Any]:
    sim_min = int(state.get("sim_time_minutes", 0))
    budgets = state.get("budgets", {})
    mood = state.get("civpop_mood", {})
    ruling = state.get("ruling_party", "the governing coalition")
    happiness = round(float(budgets.get("happiness", 0)), 1)
    safety = round(float(mood.get("safety", 0)), 1)
    active = len([a for a in state.get("activities", []) if a.get("status") == "active"])

    highlights = [b["headline"] for b in bulletins[:5]]
    highlight_text = "; ".join(highlights) if highlights else "No major breaking items in the last cycle."

    body = (
        f"KWEO Morning Digest — Day {_sim_day(sim_min)} on Worthy Islands. "
        f"{ruling} remains in office. Public happiness index {happiness}, perceived safety {safety}. "
        f"{active} active security incidents tracked island-wide. "
        f"Top wires: {highlight_text}"
    )
    return {
        "id": f"digest-{state.get('tick', 0)}-{random.randint(1000, 9999)}",
        "published_at": datetime.now(timezone.utc).isoformat(),
        "sim_day": _sim_day(sim_min),
        "sim_hour": _sim_hour(sim_min),
        "headline": "KWEO daily island digest",
        "body": body,
        "category": "daily",
        "source": "KWEO",
        "event_type": "DAILY_DIGEST",
    }


def process_news(state: dict[str, Any]) -> list[dict[str, Any]]:
    """Scan new event_log rows and append public bulletins. Returns new bulletins."""
    news = state.setdefault("news", {})
    news.setdefault("public_bulletins", [])
    news.setdefault("discord_posted_ids", [])
    processed = int(news.get("processed_event_count", 0))
    log = state.get("event_log", [])
    new_bulletins: list[dict[str, Any]] = []

    for event in log[processed:]:
        bulletin = event_to_bulletin(state, event)
        if bulletin:
            news["public_bulletins"].insert(0, bulletin)
            new_bulletins.append(bulletin)

    news["processed_event_count"] = len(log)
    if len(news["public_bulletins"]) > 80:
        news["public_bulletins"] = news["public_bulletins"][:80]
    return new_bulletins


def maybe_daily_digest(state: dict[str, Any], interval_seconds: int) -> dict[str, Any] | None:
    news = state.setdefault("news", {})
    now = datetime.now(timezone.utc)
    last_raw = news.get("last_digest_at")
    if last_raw:
        try:
            last = datetime.fromisoformat(last_raw.replace("Z", "+00:00"))
            if (now - last).total_seconds() < interval_seconds:
                return None
        except ValueError:
            pass

    recent = list(news.get("public_bulletins", []))[:12]
    digest = compose_daily_digest(state, recent)
    news.setdefault("public_bulletins", []).insert(0, digest)
    news["last_digest_at"] = now.isoformat()
    if len(news["public_bulletins"]) > 80:
        news["public_bulletins"] = news["public_bulletins"][:80]
    return digest
