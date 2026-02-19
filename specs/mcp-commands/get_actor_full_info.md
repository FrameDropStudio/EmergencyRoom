# MCP Command Spec: `get_actor_full_info`

## Purpose
Provide a structured, optimization-focused diagnostic snapshot for one actor in the currently loaded editor world. The response must include enough data to analyze transform state, component composition, rendering cost indicators, collision/physics setup, tick behavior, and key optimization risks.

## Inputs
- `name` (`string`, required): Exact actor object name (`AActor::GetName()`).
- `include_components` (`bool`, optional, default `true`): Include component-level section.
- `include_assets` (`bool`, optional, default `true`): Include referenced mesh/material/physics asset paths.
- `include_rendering` (`bool`, optional, default `true`): Include actor/component rendering-related details.
- `include_physics` (`bool`, optional, default `true`): Include actor/component physics-related details.
- `include_tick` (`bool`, optional, default `true`): Include actor/component tick configuration.
- `include_collision` (`bool`, optional, default `true`): Include actor/component collision configuration.

## Outputs
Stable object-shaped payload:
- `command`: string (`"get_actor_full_info"`)
- `actor`: object (identity/class/path/label/level/world/transform/bounds/tags/network/basic flags)
- `components`: array of component diagnostic objects (empty if excluded)
- `rendering`: object (actor-level and aggregate component rendering signals)
- `physics`: object (actor-level and aggregate component physics signals)
- `tick`: object (actor-level and aggregate component tick signals)
- `collision`: object (actor-level and aggregate component collision signals)
- `optimization_hints`: array of strings
- `warnings`: array of strings (non-fatal extraction issues / partial data notes)

Python tool output shape:
- On success:
  - `status`: `"success"`
  - `command`: `"get_actor_full_info"`
  - `actor_info`: object (the Unreal `result` payload)
- On failure:
  - `status`: `"error"`
  - `error`: string
  - `command`: `"get_actor_full_info"`
  - `actor_info`: `{}`

## Error Contract
Hard errors (`success: false` from Unreal, `status: "error"` from Python):
- Missing `name`.
- `name` is not a string.
- Optional include flags present but not bool.
- Actor not found in current world.
- Command-level unexpected exception.

Soft/partial issues:
- Reflection/property extraction failure for a sub-field or one component does not fail the command.
- Such issues are appended to `warnings`; command remains successful if core actor lookup succeeded.

Duplicate actor names:
- Unreal object names are expected unique within world object namespace for spawned actors.
- If future name collision occurs during lookup logic, return hard error with collision details.

## C++ Files To Touch
- `Plugins/UnrealMCP/Source/UnrealMCP/Private/UnrealMCPBridge.cpp`
- `Plugins/UnrealMCP/Source/UnrealMCP/Public/Commands/UnrealMCPEditorCommands.h`
- `Plugins/UnrealMCP/Source/UnrealMCP/Private/Commands/UnrealMCPEditorCommands.cpp`

## Python Files To Touch
- `K:/GameDev/Projets/unreal-mcp/Python/tools/editor_tools.py`

## Validation Plan
1. Build Unreal project/plugin C++ changes.
2. Direct Python socket smoke test:
   - invoke `UnrealConnection.send_command("get_actor_full_info", {...})`
   - verify success and response key presence.
3. MCP tool smoke test (if transport available):
   - invoke `get_actor_full_info(...)` once through MCP tool layer.
4. Report exact results for each validation step; if blocked, include failure point, reason, and required user action.
