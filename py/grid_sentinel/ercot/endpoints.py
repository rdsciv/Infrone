"""ERCOT Public API endpoint constants.

Data products consumed from https://api.ercot.com/api/public-reports
Authentication: subscription key from https://developer.ercot.com/applications/pubapi/
"""

BASE_URL = "https://api.ercot.com/api/public-reports"

# Real-Time LMP at Resource Nodes, Load Zones, and Hubs (SCED, every 5 min)
LMP_NODE_ZONE_HUB = "np6-788-cd"
LMP_PATH = f"/{LMP_NODE_ZONE_HUB}/lmp_node_zone_hub"

# Settlement Point Prices (DAM, every 15 min)
SPP_NODE_ZONE_HUB = "np6-905-cd"
SPP_PATH = f"/{SPP_NODE_ZONE_HUB}/spp_node_zone_hub"

# Actual System Load by Weather Zone (hourly)
SYSTEM_LOAD = "np6-235-cd"
SYSTEM_LOAD_PATH = f"/{SYSTEM_LOAD}/act_sys_load_by_wzn"

# Real-Time Price Adders (ORDC, every 5 min via SCED)
RT_PRICE_ADDERS = "np6-323-cd"
RT_PRICE_ADDERS_PATH = f"/{RT_PRICE_ADDERS}/rt_price_adders"

# Indicative ORDC and Reliability Deployment Price (real-time)
INDICATIVE_ORDC = "np6-325-cd"
INDICATIVE_ORDC_PATH = f"/{INDICATIVE_ORDC}/indicative_ordc"

# Query parameter keys
PARAM_SETTLEMENT_POINT = "settlementPoint"
PARAM_DELIVERY_DATE = "deliveryDate"
PARAM_WEATHER_ZONE = "weatherZone"
PARAM_SCED_TIMESTAMP = "SCEDTimestamp"
