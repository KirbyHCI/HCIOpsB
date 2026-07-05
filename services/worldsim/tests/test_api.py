from pathlib import Path
import os
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from fastapi.testclient import TestClient

from app.main import app


def test_api_endpoints_basic() -> None:
    client = TestClient(app)

    assert client.get("/health").status_code == 200
    assert client.get("/v1/worldsim/health").status_code == 200
    assert client.get("/v1/worldsim/state").status_code == 200
    assert client.get("/v1/worldsim/economy").status_code == 200
    assert client.get("/v1/worldsim/politics").status_code == 200
    assert client.get("/v1/worldsim/companies").status_code == 200

    presence = client.get("/v1/worldsim/presence", params={"x": 900, "z": 900, "radius": 700})
    assert presence.status_code == 200
    payload = presence.json()
    assert "actors" in payload and "activities" in payload and "hideouts" in payload


def test_query_token_auth_and_report_fallback() -> None:
    previous = os.environ.get("HOB_WORLDSIM_TOKEN")
    os.environ["HOB_WORLDSIM_TOKEN"] = "test-token"
    try:
        client = TestClient(app)
        assert client.get("/v1/worldsim/health").status_code == 401
        assert client.get("/v1/worldsim/health?t=test-token").status_code == 200

        idem = f"qk-{uuid.uuid4().hex[:10]}"
        response = client.post(
            f"/v1/worldsim/events/report?t=test-token&idem_key={idem}&type=CRIMINAL_FINE&player_id=p1&x=100&z=100&proof=false"
        )
        assert response.status_code == 200
        payload = response.json()
        assert payload["accepted"] is True
    finally:
        if previous is None:
            os.environ.pop("HOB_WORLDSIM_TOKEN", None)
        else:
            os.environ["HOB_WORLDSIM_TOKEN"] = previous
