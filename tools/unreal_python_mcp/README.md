# Unreal Python MCP Bridge

This folder contains a custom MCP server that forwards tool calls to Unreal Editor through the Unreal Python API.

## What This Gives You

- `ue_exec_python`: run Python in editor context (`unreal` available).
- `ue_call`: call a `unreal.*` symbol by dot path.
- `ue_introspect`: discover members to help Codex find APIs dynamically.
- `ue_ping`: check connectivity.
- `ue_bridge_config`: inspect active host/port/config source.

## Architecture

1. `Content/Python/init_unreal.py` auto-runs at Unreal startup.
2. It starts `Content/Python/ue_mcp_bridge.py`, a localhost HTTP bridge inside Unreal.
3. `tools/unreal_python_mcp/server.py` is a stdio MCP server that calls the bridge.

## One-Time Setup

1. Open the project once in Unreal Editor (after pulling these files).
2. Ensure plugins are enabled:
   - `PythonScriptPlugin`
   - `EditorScriptingUtilities`
3. Restart Unreal Editor if prompted.

On startup, the bridge writes:

- `Saved/UnrealPythonMCP/bridge_config.json`

This file contains host, port, and token used by the MCP server.

## Local Test

With Unreal Editor open on this project:

```powershell
python tools/unreal_python_mcp/server.py --project-root K:\GameDev\Projets\EmergencyRoom --self-test
```

Expected result: JSON with `"ok": true`.

## Register In Codex MCP

Use your Codex MCP config to launch:

```text
python K:\GameDev\Projets\EmergencyRoom\tools\unreal_python_mcp\server.py --project-root K:\GameDev\Projets\EmergencyRoom
```

If you want fixed overrides (optional), set:

- `UE_MCP_BRIDGE_HOST`
- `UE_MCP_BRIDGE_PORT`
- `UE_MCP_BRIDGE_TOKEN`
- `UE_MCP_BRIDGE_CONFIG`

## Notes

- Bridge listens on `127.0.0.1` only.
- Keep Unreal Editor running while Codex uses this MCP.
- Returned values are JSON-safe serialized snapshots, not live UObject handles.

## API Catalog (Auto-Generated)

This project now generates a local API catalog on editor startup:

- Source stub: `Intermediate/PythonStub/unreal.py`
- Catalog output: `Saved/UnrealPythonMCP/api_catalog.json`

The startup trigger is in `Content/Python/init_unreal.py`, which schedules
`Content/Python/api_catalog.py` after launch so the stub has time to be generated.

## Refresh Full Python Docs/Stub via Commandlet

Use:

```powershell
powershell -ExecutionPolicy Bypass -File tools/unreal_python_mcp/generate_python_api_docs.ps1
```

Optional flags:

- `-NoHtml:$false` to also build HTML docs (slow).
- `-UERoot "K:\GameDev\UE_5.7"` to point to another engine install.
