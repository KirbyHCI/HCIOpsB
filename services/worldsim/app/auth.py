"""Authentication helpers for the worldsim API."""

from __future__ import annotations

import os

from fastapi import Header, HTTPException, Query


def require_token(
    x_hob_token: str | None = Header(default=None),
    t: str | None = Query(default=None),
) -> None:
    """Require auth token when HOB_WORLDSIM_TOKEN is configured.

    Reforger RestApi strips custom headers in some deployments, so query param
    token (?t=...) is accepted as the primary integration path.
    """
    expected = os.getenv("HOB_WORLDSIM_TOKEN", "").strip()
    if not expected:
        # Local development mode without token.
        return

    if t == expected:
        return

    if x_hob_token == expected:
        return

    if (t or "").strip() or (x_hob_token or "").strip():
        raise HTTPException(status_code=401, detail="invalid token")

    raise HTTPException(status_code=401, detail="missing token")

