# MCP Command Spec: `capture_editor_screenshot`

## Purpose
Capture a screenshot from Unreal Editor context for Codex diagnostics, supporting both:
- full editor window capture (`target = "editor"`)
- active editor viewport capture (`target = "viewport"`)

The command must save PNG files with deterministic default location behavior and auto-increment naming to avoid overwriting existing files.

## Inputs
- `target` (`string`, required): One of `"editor"` or `"viewport"`.
- `file_path` (`string`, optional): Absolute or project-relative directory and/or file path.
- `file_name` (`string`, optional): Base filename to use when `file_path` is a directory or omitted.
- `resolution` (`object`, optional): `{ "width": int, "height": int }`, both required when object is provided.
- `show_ui` (`bool`, optional, default `true`): Include UI overlays when possible.

### Input Resolution Rules
- If both `file_path` and `file_name` are omitted: save under `<Project>/Saved/Screenshots/` with generated filename.
- If `file_path` points to a directory: use `file_name` or generated filename in that directory.
- If `file_path` points to a file: use that as base path and ignore `file_name`.
- Extension defaults to `.png` when missing.
- Existing files are never overwritten; append `_001`, `_002`, etc.

## Outputs
Stable object-shaped payload:
- `success` (`bool`)
- `message` (`string`)
- `screenshot_path` (`string`)
- `target` (`string`)
- `width` (`int`, optional)
- `height` (`int`, optional)

Python tool output shape mirrors this object on success and returns the same keys with:
- `success: false`
- `message` containing the failure reason

## Error Contract
Hard errors:
- Missing required `target`
- Invalid `target` (not `editor`/`viewport`)
- `resolution` object missing `width` or `height`
- Non-positive resolution values
- Invalid or non-writable output directory
- No active editor window/viewport available for requested capture target
- Capture operation failed

Behavior note:
- `show_ui` is best-effort by target; when unsupported for a path, command still returns clear behavior in `message`.

## C++ Files To Touch
- `Plugins/UnrealMCP/Source/UnrealMCP/Private/UnrealMCPBridge.cpp`
- `Plugins/UnrealMCP/Source/UnrealMCP/Public/Commands/UnrealMCPEditorCommands.h`
- `Plugins/UnrealMCP/Source/UnrealMCP/Private/Commands/UnrealMCPEditorCommands.cpp`

## Python Files To Touch
- `K:/GameDev/Projets/unreal-mcp/Python/tools/editor_tools.py`
- `K:/GameDev/Projets/unreal-mcp/Python/unreal_mcp_server.py` (prompt text update for new command name)

## Validation Plan
1. Build Unreal plugin/project after C++ changes.
2. If build fails due to locked binaries, request user to close Unreal Editor and rerun build.
3. Run direct Python socket smoke test for:
   - `capture_editor_screenshot(target="editor")`
   - `capture_editor_screenshot(target="viewport")`
4. If MCP transport is available, call tool once through MCP layer.
5. Report each validation result explicitly; if blocked, include exact failure point and required user action.
