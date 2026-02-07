import traceback

import unreal

try:
    import ue_mcp_bridge

    result = ue_mcp_bridge.start_bridge()
    unreal.log("[UE-MCP] init_unreal startup result: {}".format(result))
except Exception:
    unreal.log_error("[UE-MCP] Failed to start bridge from init_unreal.py")
    unreal.log_error(traceback.format_exc())

try:
    import api_catalog

    schedule = api_catalog.schedule_api_catalog_export(delay_seconds=20.0, timeout_seconds=240.0)
    unreal.log("[UE-MCP] API catalog schedule result: {}".format(schedule))
except Exception:
    unreal.log_error("[UE-MCP] Failed to schedule Python API catalog generation")
    unreal.log_error(traceback.format_exc())
