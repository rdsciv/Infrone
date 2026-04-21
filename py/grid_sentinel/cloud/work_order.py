"""Maintenance work order generation from anomaly reports."""

from __future__ import annotations

from grid_sentinel.cloud.finding_schema import InspectionFinding


def generate_work_order_description(finding: InspectionFinding) -> str:
    """Generate a structured work order description from an inspection finding."""
    lines = [
        f"AUTOMATED INSPECTION FINDING - {finding.anomaly.risk_level}",
        "",
        f"Detection: {finding.anomaly.anomaly_class} "
        f"(confidence: {finding.anomaly.confidence:.0%})",
        f"Thermal Delta: {finding.anomaly.thermal_delta_c:.1f}°C above ambient",
        f"Risk Score: {finding.anomaly.risk_score:.2f} ({finding.anomaly.risk_level})",
        "",
        f"Location: ({finding.location.lat:.6f}, {finding.location.lon:.6f}) "
        f"at {finding.location.alt_agl_m:.0f}m AGL",
        "",
        f"ERCOT Context:",
        f"  Settlement Point: {finding.grid_context.settlement_point}",
        f"  LMP: ${finding.grid_context.lmp_usd_mwh:.2f}/MWh",
        f"  Grid Stress: {finding.grid_context.grid_stress}",
        f"  Operating Reserves: {finding.grid_context.operating_reserve_mw:.0f} MW",
        "",
        "VLM Analysis:",
        f"  {finding.anomaly.vlm_description}",
    ]
    return "\n".join(lines)


def recommended_timeframe(risk_level: str) -> str:
    """Map risk level to recommended maintenance timeframe."""
    return {
        "CRITICAL": "IMMEDIATE - within 4 hours",
        "HIGH": "URGENT - within 24 hours",
        "MODERATE": "SCHEDULED - within 7 days",
        "LOW": "ROUTINE - next scheduled maintenance",
    }.get(risk_level, "SCHEDULED - within 7 days")
