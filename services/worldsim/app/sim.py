"""Async simulation ticker for the worldsim service."""

from __future__ import annotations

import asyncio
import logging
import os

from app.store import WorldStore


class WorldSimTicker:
    """Runs tick updates at live or background (quarter-speed) cadence."""

    def __init__(
        self,
        store: WorldStore,
        live_tick_seconds: float | None = None,
        idle_tick_seconds: float | None = None,
    ) -> None:
        self.store = store
        self.live_tick_seconds = max(0.25, float(live_tick_seconds or os.getenv("WORLDSIM_TICK_SECONDS_LIVE", "1.0")))
        self.idle_tick_seconds = max(0.25, float(idle_tick_seconds or os.getenv("WORLDSIM_TICK_SECONDS_IDLE", "4.0")))
        self._task: asyncio.Task[None] | None = None
        self._stop = asyncio.Event()
        self._logger = logging.getLogger("worldsim.ticker")

    @property
    def running(self) -> bool:
        return self._task is not None and not self._task.done()

    async def start(self) -> None:
        if self.running:
            return
        self._stop.clear()
        self._task = asyncio.create_task(self._loop(), name="worldsim-ticker")
        self._logger.info(
            "worldsim ticker started (live=%ss idle=%ss)",
            self.live_tick_seconds,
            self.idle_tick_seconds,
        )

    async def stop(self) -> None:
        self._stop.set()
        if self._task:
            await self._task
            self._task = None
        self._logger.info("worldsim ticker stopped")

    def _current_interval(self) -> float:
        if self.store.is_server_live():
            return self.live_tick_seconds
        return self.idle_tick_seconds

    async def _loop(self) -> None:
        while not self._stop.is_set():
            try:
                self.store.tick()
            except Exception:  # noqa: BLE001
                self._logger.exception("worldsim tick failed")
            await asyncio.sleep(self._current_interval())
