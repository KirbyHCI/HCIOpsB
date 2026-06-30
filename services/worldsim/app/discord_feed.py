"""Discord webhook posts for WorldSim news (arma-op_worthwhile channel)."""

from __future__ import annotations

import json
import logging
import os
import urllib.error
import urllib.request
from datetime import datetime, timezone
from typing import Any

logger = logging.getLogger("worldsim.discord")

MAJOR_DISCORD_TYPES = {
    "ELECTION",
    "KILL_LEADER",
    "CAPTURE_LEADER",
    "DESTROY_SITE",
    "UNJUSTIFIED_FORCE",
    "PROTEST_SCHEDULED",
    "CIVILIAN_EMERGENCY",
    "PMC_SERVICE_DISPATCH",
    "DAILY_DIGEST",
}


def resolve_webhook_url() -> str:
    return (
        os.getenv("WORLDSIM_DISCORD_WEBHOOK_URL", "").strip()
        or os.getenv("DISCORD_WEBHOOK_ARMA_OP_WORTHWHILE", "").strip()
        or os.getenv("ERIS_DISCORD_WEBHOOK_ARMA_OP_WORTHWHILE", "").strip()
    )


def _post_webhook(url: str, content: str) -> bool:
    if not url:
        return False
    payload = json.dumps({"content": content[:1900]}).encode("utf-8")
    req = urllib.request.Request(
        url,
        data=payload,
        headers={
            "Content-Type": "application/json",
            "User-Agent": "HCIOpsB-WorldSim/1.0",
        },
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=15) as resp:
            return 200 <= resp.status < 300
    except urllib.error.HTTPError as exc:
        logger.warning("discord webhook HTTP %s: %s", exc.code, exc.read()[:200])
    except Exception as exc:  # noqa: BLE001
        logger.warning("discord webhook failed: %s", exc)
    return False


def format_discord_message(bulletin: dict[str, Any], sim_mode: str) -> str:
    tag = "🟢 LIVE" if sim_mode == "live" else "🕓 BACKGROUND SIM"
    headline = bulletin.get("headline", "Worthy Islands update")
    body = bulletin.get("body", "")
    category = bulletin.get("category", "regional").upper()
    return f"**[{category}] {headline}** ({tag})\n{body}"


def should_post_bulletin(state: dict[str, Any], bulletin: dict[str, Any]) -> bool:
    event_type = str(bulletin.get("event_type", ""))
    if event_type not in MAJOR_DISCORD_TYPES:
        return False
    news = state.setdefault("news", {})
    posted: list[str] = news.setdefault("discord_posted_ids", [])
    bulletin_id = str(bulletin.get("id", ""))
    if not bulletin_id or bulletin_id in posted:
        return False
    return True


def mark_posted(state: dict[str, Any], bulletin_id: str) -> None:
    news = state.setdefault("news", {})
    posted: list[str] = news.setdefault("discord_posted_ids", [])
    posted.insert(0, bulletin_id)
    if len(posted) > 200:
        del posted[200:]


def post_bulletins(state: dict[str, Any], bulletins: list[dict[str, Any]], sim_mode: str) -> int:
    url = resolve_webhook_url()
    if not url:
        return 0

    posted_count = 0
    for bulletin in bulletins:
        if not should_post_bulletin(state, bulletin):
            continue
        msg = format_discord_message(bulletin, sim_mode)
        if _post_webhook(url, msg):
            mark_posted(state, str(bulletin["id"]))
            posted_count += 1
    return posted_count


def maybe_daily_discord(state: dict[str, Any], digest: dict[str, Any] | None, sim_mode: str) -> bool:
    if not digest:
        return False
    return post_bulletins(state, [digest], sim_mode) > 0


def last_discord_daily_age_seconds(state: dict[str, Any]) -> float | None:
    news = state.get("news", {})
    last_raw = news.get("last_discord_daily_at")
    if not last_raw:
        return None
    try:
        last = datetime.fromisoformat(last_raw.replace("Z", "+00:00"))
        return (datetime.now(timezone.utc) - last).total_seconds()
    except ValueError:
        return None
