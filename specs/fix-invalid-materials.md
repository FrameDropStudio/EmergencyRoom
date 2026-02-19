# Fix Invalid Materials

Status: DRAFT

## Requirements

1. When loading `Hospital1`, eliminate `LogStaticMesh: Warning: Invalid material ... used on Nanite static mesh ...` warnings.
2. Fix the issue at asset/component level, not by globally disabling Nanite for the whole project.
3. Keep visual intent of affected assets (emissive and glass appearance) while removing compatibility warnings.
4. Scope changes to assets actually implicated by `Hospital1` load.
5. Add repeatable validation that proves warning count is reduced to `0` for this warning class on `Hospital1` load.

## Context Notes

- Latest log analyzed: `Saved/Logs/Moba.log`.
- `Hospital1` load immediately precedes warning burst.
- Warning class: Nanite static mesh with unsupported translucent material blend mode.
- Current warning count: `717`.
- Affected materials:
  - `MI_AI_vol14_emissive_02` (`567`)
  - `Inst_Glass_01` (`150`)
- Affected meshes:
  - `SM_AI_vol14_medical_lamp_2_1`
  - `SM_AI_vol14_medical_lamp_4_1`
  - `SM_AI_vol14_medical_lamp_5_1`
  - `SM_AI_vol14_Screen_xray_1_1`
  - `SM_AI_vol14_surgical_lighting_1_1`
  - `SM_AI_vol14_Wall_panel_1_1`
  - `SM_Coffee_Machine`
  - `SM_Vending_Machine_01`
- UE source confirmation:
  - `K:/GameDev/UE_5.7/Engine/Source/Runtime/Engine/Public/Rendering/NaniteResourcesHelper.h` logs this warning for unsupported blend modes.
  - Engine note recommends using component-level `Disallow Nanite` as a targeted mitigation.

## MCP Context Snapshot

### Servers / Tool Domains

- `unrealMCP`: Unreal Editor/world/blueprint/node/UMG operations.
- `rider`: IDE-aware file/project/build/run operations.
- `terminal`: repository and log inspection.
- `context7`: external docs retrieval if needed.
- `session resources/templates`: none published in current session.

### Capability Matrix

- Capability: `Editor control and world inspection`
  - Tools: Unreal editor operations (`open_level`, actor find/inspect/set).
  - Use Cases: load `Hospital1`, inspect actor/component state, apply targeted property fixes.
  - Preconditions: Unreal Editor running with MCP bridge.
  - Fallback: log-driven offline analysis and code/content edits.
- Capability: `Blueprint/graph operations`
  - Tools: blueprint and node operations.
  - Use Cases: adjust Blueprint-authored components when warning source is Blueprint defaults.
  - Preconditions: target Blueprint assets available.
  - Fallback: manual Blueprint editor corrections.
- Capability: `Build and compile validation`
  - Tools: Rider build operations.
  - Use Cases: validate no C++ regressions.
  - Preconditions: project resolvable by Rider MCP.
  - Fallback: CLI build.
- Capability: `Log diagnostics`
  - Tools: terminal search/parsing.
  - Use Cases: warning counts before/after and regression checks.
  - Preconditions: fresh log generated from load/repro.
  - Fallback: Output Log manual verification.

## Unreal MCP Command Inventory

### Current Commands by Group

- editor:
  - `get_actors_in_level`
  - `find_actors_by_name`
  - `spawn_actor`
  - `create_actor`
  - `delete_actor`
  - `set_actor_transform`
  - `get_actor_properties`
  - `get_actor_full_info`
  - `set_actor_property`
  - `set_actor_component_property`
  - `open_level`
  - `spawn_blueprint_actor`
  - `focus_viewport`
  - `capture_editor_screenshot`
  - `take_screenshot`
- blueprint:
  - `create_blueprint`
  - `add_component_to_blueprint`
  - `set_component_property`
  - `set_physics_properties`
  - `compile_blueprint`
  - `set_blueprint_property`
  - `set_static_mesh_properties`
  - `set_pawn_properties`
- node:
  - `connect_blueprint_nodes`
  - `add_blueprint_get_self_component_reference`
  - `add_blueprint_self_reference`
  - `find_blueprint_nodes`
  - `add_blueprint_event_node`
  - `add_blueprint_input_action_node`
  - `add_blueprint_function_node`
  - `add_blueprint_get_component_node`
  - `add_blueprint_variable`
- project:
  - `create_input_mapping`
- umg:
  - `create_umg_widget_blueprint`
  - `add_text_block_to_widget`
  - `add_button_to_widget`
  - `bind_widget_event`
  - `set_text_block_binding`
  - `add_widget_to_viewport`

### Commands Selected for This Feature

- `open_level`: reproduce warning context on `Hospital1`.
- `find_actors_by_name`: locate candidate actors referencing affected meshes.
- `get_actor_full_info`: inspect component/material and rendering flags.
- `set_actor_property`: apply targeted actor-level mitigation when directly supported.
- `capture_editor_screenshot`: capture visual verification evidence if needed.

### Not Used (Reason)

- `umg` group: not relevant to static mesh Nanite/material warning class.
- `project/create_input_mapping`: unrelated to rendering/material compatibility.
- most `node` graph construction commands: not required unless root cause is Blueprint graph setup.

## MCP Integration Plan

- Design phase MCP usage: command and capability inventory plus live session snapshot.
- Architect phase MCP usage: validate what can be fixed by current Unreal MCP command surface vs code/content changes.
- Developer phase MCP usage: execute editor repro/inspection, perform targeted fix path, and run build/log validation.
- Post-implementation validation via MCP:
  - open `Hospital1`
  - regenerate/inspect latest log
  - assert `Invalid material ... Nanite static mesh` count is `0`
  - run Rider build before completion
