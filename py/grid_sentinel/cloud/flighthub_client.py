"""FlightHub 2 REST API client for uploading inspection findings and creating work orders."""

from __future__ import annotations

import logging

import aiohttp

from grid_sentinel.cloud.finding_schema import InspectionFinding

logger = logging.getLogger(__name__)


class FlightHubClient:
    def __init__(self, api_url: str, api_key: str) -> None:
        self._api_url = api_url.rstrip("/")
        self._api_key = api_key
        self._session: aiohttp.ClientSession | None = None

    async def _ensure_session(self) -> aiohttp.ClientSession:
        if self._session is None or self._session.closed:
            self._session = aiohttp.ClientSession(
                headers={
                    "Authorization": f"Bearer {self._api_key}",
                    "Content-Type": "application/json",
                }
            )
        return self._session

    async def close(self) -> None:
        if self._session and not self._session.closed:
            await self._session.close()

    async def upload_finding(self, finding: InspectionFinding) -> str | None:
        """Upload an inspection finding. Returns finding ID on success."""
        session = await self._ensure_session()
        url = f"{self._api_url}/api/v1/findings"
        try:
            async with session.post(url, json=finding.model_dump(by_alias=True)) as resp:
                if resp.status in (200, 201):
                    data = await resp.json()
                    finding_id = data.get("id", finding.finding_id)
                    logger.info("Finding uploaded: %s", finding_id)
                    return finding_id
                text = await resp.text()
                logger.error("FlightHub upload failed %d: %s", resp.status, text[:200])
                return None
        except Exception:
            logger.exception("Failed to upload finding to FlightHub")
            return None

    async def create_work_order(
        self,
        finding_id: str,
        severity: str,
        description: str,
        location_name: str,
    ) -> str | None:
        """Create a maintenance work order linked to a finding."""
        session = await self._ensure_session()
        url = f"{self._api_url}/api/v1/work-orders"
        payload = {
            "finding_id": finding_id,
            "severity": severity,
            "description": description,
            "location_name": location_name,
            "status": "open",
        }
        try:
            async with session.post(url, json=payload) as resp:
                if resp.status in (200, 201):
                    data = await resp.json()
                    wo_id = data.get("id", "")
                    logger.info("Work order created: %s for finding %s", wo_id, finding_id)
                    return wo_id
                text = await resp.text()
                logger.error("Work order creation failed %d: %s", resp.status, text[:200])
                return None
        except Exception:
            logger.exception("Failed to create work order")
            return None
