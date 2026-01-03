# EmergencyRoom2 Architecture

This document summarizes the current architecture of the **EmergencyRoom2** Unreal Engine project. It is intended as a high‑level map for CodexCLI and contributors, with concrete pointers into the repository and key runtime systems.

## 1. Project Overview

EmergencyRoom2 is an Unreal Engine project built around a gameplay loop of **Hub** and **Night Shift** phases. The codebase is organized as a single primary gameplay module (`LOD`) and uses Unreal’s framework classes, subsystems, and the Gameplay Ability System (GAS) to orchestrate game flow, player interactions, AI, and UI.

## 2. Repository Layout

- `Moba.uproject`
  - Unreal project descriptor.
- `Source/`
  - C++ gameplay code (module `LOD`).
- `Content/`
  - Unreal assets (maps, blueprints, UI assets, data assets, etc.).
- `Config/`
  - Default configuration (`*.ini`) for project settings, input mappings, and subsystem configuration.
- `Plugins/`
  - External or internal plugins used by the project.
- `Docs/`
  - Feature and system documentation notes.

## 3. Primary Gameplay Module: `LOD`

All runtime gameplay code is within `Source/LOD`. The module is split into **Public** and **Private** folders, mirroring Unreal’s recommended structure:

- `Source/LOD/Public/` → public headers exported by the module.
- `Source/LOD/Private/` → private implementation.

Key domain directories (present in both `Public` and `Private`):

- `Framework/` – GameMode/GameState and run-loop orchestration.
- `Subsystems/` – gameplay services using Unreal’s subsystem framework.
- `Characters/` – player and patient actors.
- `GAS/` – Gameplay Ability System (abilities, tags, attributes).
- `UI/` – frontend and in‑game UI widgets and UI subsystems.
- `Interaction/` – interaction logic (beds, carryables, treatment targets).
- `Behavior/` – AI behavior or logic scaffolding.
- `Environment/` – environment actors and systems.
- `Components/` – reusable actor components.
- `Data/` – data assets and data-driven definitions.
- `Shop/` – shop items, item boxes, and purchasing flows.
- `Interfaces/` – shared interfaces across systems.

## 4. Core Game Flow (Hub ↔ Night Shift)

### 4.1 Game Modes & Game States

Key framework classes live in `Source/LOD/Public/Framework/`:

- **Hub Phase**
  - `AEMRHubGameMode` (`Framework/EMRHubGameMode.h/.cpp`)
  - `AEMRHubGameState` (`Framework/EMRHubGameState.h/.cpp`)
- **Night Shift Phase**
  - `AEMRNightShiftGameMode` (`Framework/EMRNightShiftGameMode.h/.cpp`)
  - `AEMRNightShiftGameState` (`Framework/EMRNightShiftGameState.h/.cpp`)
- **Lobby Phase**
  - `AEMRLobbyGameMode` (`Framework/EMRLobbyGameMode.h/.cpp`)
  - `AEMRLobbyGameState` (`Framework/EMRLobbyGameState.h/.cpp`)

**High-level flow**

1. **Hub** starts a new run or continues a previous run.
2. **Hub** prepares cycle data and selects a Night Shift definition.
3. Server travel transitions into the **Night Shift** map.
4. Night Shift runs patient spawning, treatment, and run progression.
5. The run ends, state is persisted, and flow returns to **Hub**.

### 4.2 Run Progression & Rules

The run loop is orchestrated by GameModes, while long‑lived state lives in GameInstance subsystems:

- `UEMRRunProgressionSubsystem` – caches/rehydrates run state and handles economy snapshots.
- `UEMRRunRulesSubsystem` – owns rule evaluation for phases, completion, and cycle setup.

Both are referenced by Hub and Night Shift GameModes to keep the run consistent across map travels.

## 5. Subsystems (Service Layer)

Subsystems provide shared gameplay services. They live in `Source/LOD/Public/Subsystems/`:

- **GameInstance Subsystems**
  - `UEMRRunProgressionSubsystem`
  - `UEMRRunRulesSubsystem`
  - `UEMRLocalizationSubsystem`
  - `UEMRNavigationIntentSubsystem` (bridges gameplay tag changes to `GameplayMessageSubsystem`)
  - `UEMRExamQueueSubsystem` (tracks triage/exam queue flow)
  - `UEMRTreatmentSubsystem` (patient treatment flow)
- **World Subsystems**
  - `UEMRPatientPoolSubsystem` (patient class pool and pre‑warm)
  - `UEMRShopItemPoolSubsystem`
- **Tickable World Subsystems**
  - `UEMRNightShiftSpawnSubsystem` (runtime spawning for Night Shift)

Subsystem configuration is data-driven via `UEMRSubsystemConfig` (`Subsystems/EMRSubsystemConfig.h`) which is loaded by `UEMRAssetManager`.

## 6. Gameplay Ability System (GAS)

The Gameplay Ability System resides in `Source/LOD/Public/GAS/` and includes:

- `EMRTags.h` – central gameplay tag definitions.
- Abilities: e.g. `EMRGameplayAbility_Interact`, `EMRGameplayAbility_PickItem`, `EMRGameplayAbility_OpenMachineUI`.
- Ability usage across players, patients, and items.

GAS is tied into the **PlayerState** and **GameState** to enable team abilities and replicated attribute changes.

## 7. Characters & Controllers

Located in `Source/LOD/Public/Characters/`:

- **Player**
  - `AEMRPlayerCharacter` – movement, input, interaction targeting.
  - `AEMRPlayerController` – possession, interaction hooks, UI triggers.
  - `AEMRPlayerState` – ability system ownership and initialization.
- **Patient**
  - `AEMRPatient` – AI‑driven patient actor, implements interaction and GAS interfaces.
  - `AEMRAIController` – patient AI controller.
  - `EMRPatientData` – patient identity/definition data assets.

## 8. Interaction & Treatment

Interaction and treatment logic is split between components, interaction actors, and subsystems:

- `Interaction/` – interactable actors (e.g., `EMRTreatmentBed`).
- `Components/` – reusable gameplay components (carryables, interaction helpers).
- `Subsystems/EMRTreatmentSubsystem` – governs patient treatment transitions.
- GAS abilities used for interact, pick up, place, and treatment actions.

## 9. UI Architecture

UI lives in `Source/LOD/Public/UI/` and is broken down by domain:

- **Frontend** (menus/lobby/flow)
  - `UI/Frontend/` widgets, controllers, and async actions.
- **Hub** & **Night Shift** widgets
  - e.g. `EMRNightShiftStatusWidget`, `EMRCommonHubNightShiftSelectionWidget`.
- **Common UI Subsystems**
  - `UEMRUIManagerSubsystem` for layout and root widget management.

Widgets are integrated with gameplay state (GameState/Subsystems) through bindings and cached references.

## 10. Data‑Driven Configuration

Data assets underpin most gameplay configuration:

- `Data/EMRNightShiftDefinition` – Night Shift definitions (timers, tag sets, map info).
- `Data/EMRRunRulesData` – designer‑editable run rules.
- `Subsystems/EMRSubsystemConfig` – collection of mappings and configuration tables for subsystems.

These assets are loaded by `UEMRAssetManager` and injected into subsystems on initialization.

## 11. Networking & Replication

- GameModes run server‑authoritative logic (Night Shift progression, travel).
- GameStates replicate run status and team attributes to clients.
- GAS uses replicated attributes and tags for gameplay feedback and flow control.
- Player controllers and characters handle client‑side input and UI updates.

## 12. Build & Targets

- `Source/LOD/LOD.Build.cs` – module build settings.
- `Source/LOD.Target.cs` and `Source/LODEditor.Target.cs` – build targets.

## 13. Logging & Debugging

Logging macros and debug widgets are provided for gameplay troubleshooting:

- `EMRLogMacros` (common logging helpers).
- `EMRNightShiftDebugWidget` (UI for runtime inspection of Night Shift state).

## 14. Extension Points

When adding new features:

- **Gameplay flow** → extend GameModes/GameState in `Framework/`.
- **Long‑lived services** → add GameInstance or World subsystems in `Subsystems/`.
- **Player actions** → add GAS abilities in `GAS/Abilities/` and tags in `GAS/EMRTags.h`.
- **UI flows** → add widgets under `UI/` and bind to GameState/Subsystems.
- **Data‑driven content** → add data assets under `Data/` or `Content/` and load via `UEMRAssetManager`.

## 15. Quick Component Map (Text Diagram)

```
            +-----------------------------+
            |         GameInstance        |
            |  (RunRules/Progression/...) |
            +--------------+--------------+
                           |
                           v
+-------------------+  +--------------------+  +-------------------+
| Hub GameMode      |  | NightShift GameMode |  | Lobby GameMode    |
| + GameState       |  | + GameState         |  | + GameState       |
+---------+---------+  +---------+----------+  +---------+---------+
          |                      |                       |
          v                      v                       v
  Subsystems & Data     Spawn/Patient/Treatment      Player Slots
          |
          v
     UI & GAS
```

---

If you need this document expanded with concrete maps, blueprint flows, or asset naming conventions, you can add sections under **UI**, **Data**, and **Content** with the exact asset paths from the `Content/` folder.
