"""Structured prompts for VLM anomaly description."""

ANOMALY_DESCRIPTION_PROMPT = """\
You are an expert power infrastructure inspector analyzing a thermal anomaly \
detected by an autonomous drone inspection system.

Component location: {lat:.6f}, {lon:.6f} at {alt:.1f}m AGL
Detection: {class_name} (confidence: {confidence:.0%})
Thermal delta: {delta_t:.1f}°C above ambient
Grid context: ERCOT settlement point {settlement_point}, \
LMP ${lmp:.2f}/MWh, grid stress: {stress_level}

Analyze the thermal and visible images. Provide:
1. LIKELY CAUSE: One sentence identifying the most probable failure mode
2. SEVERITY: Rate as Minor/Moderate/Severe/Critical with brief justification
3. RECOMMENDED ACTION: Specific maintenance action and timeframe \
(immediate/24h/7d/30d/routine)

Be concise. Use power engineering terminology."""


ORBIT_SUMMARY_PROMPT = """\
You are reviewing multiple thermal captures from an investigation orbit \
around a flagged infrastructure component.

Component: {component_type} at {lat:.6f}, {lon:.6f}
Number of captures: {num_captures}
Maximum thermal delta: {max_delta:.1f}°C
Risk score: {risk_score:.2f} ({risk_level})

Summarize findings from the orbital inspection in 2-3 sentences. \
Note any angular variation in thermal signature that might indicate \
directional heat source vs uniform heating."""


def format_anomaly_prompt(
    lat: float,
    lon: float,
    alt: float,
    class_name: str,
    confidence: float,
    delta_t: float,
    settlement_point: str,
    lmp: float,
    stress_level: str,
) -> str:
    return ANOMALY_DESCRIPTION_PROMPT.format(
        lat=lat,
        lon=lon,
        alt=alt,
        class_name=class_name,
        confidence=confidence,
        delta_t=delta_t,
        settlement_point=settlement_point,
        lmp=lmp,
        stress_level=stress_level,
    )


def format_orbit_summary_prompt(
    component_type: str,
    lat: float,
    lon: float,
    num_captures: int,
    max_delta: float,
    risk_score: float,
    risk_level: str,
) -> str:
    return ORBIT_SUMMARY_PROMPT.format(
        component_type=component_type,
        lat=lat,
        lon=lon,
        num_captures=num_captures,
        max_delta=max_delta,
        risk_score=risk_score,
        risk_level=risk_level,
    )
