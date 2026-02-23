# EmergencyRoom Architecture

This document summarizes the current architecture of the Unreal Engine project in this repository (`Moba.uproject`, gameplay module `LOD`). It is a high-level map for contributors and CodexCLI, with concrete pointers to the runtime systems that currently exist in code.

## 1. Project Snapshot

- **Engine**: Unreal Engine `5.7` (`Moba.uproject`)
- **Primary gameplay module**: `LOD`
- **Core gameplay loop (currently used)**: `Frontend -> Hub -> NightShift -> Hub/Frontend`
- **Primary architecture style**:
  - Unreal framework classes (`GameMode`, `GameState`, `PlayerController`, `PlayerState`)
  - Subsystem-based service layer (`GameInstance`, `LocalPlayer`, `World`, `TickableWorld`)
  - Gameplay Ability System (GAS) for interaction/treatment/player actions
  - CommonUI-based frontend + in-game UI stack
  - Data-driven gameplay configuration via data assets and data tables

## 2. Repository Layout (Current)

- `Moba.uproject`
  - UE project descriptor (engine association `5.7`, module + plugin list)
- `Source/`
  - C++ gameplay code (module `LOD`)
- `Content/`
  - Maps, Blueprints, widgets, meshes, materials, data assets, etc.
- `Config/`
  - Runtime/editor configuration (`DefaultEngine.ini`, `DefaultInput.ini`, tags, scalability, localization)
- `Plugins/`
  - Third-party and internal plugins (e.g. Steam sessions, ProximityVoice, GameplayMessageRouter, UnrealMCP)
- `specs/`
  - Feature notes, debugging/optimization worklogs, change specs, test notes
- `tools/`
  - Project helper scripts/tooling
- `.codex/`
  - Codex agent/workflow configuration for this repo

## 3. Gameplay Module `LOD`

All runtime gameplay code lives under `Source/LOD`, split into:

- `Source/LOD/Public/` - exported headers
- `Source/LOD/Private/` - implementations and tests

Major code domains currently present:

- `Framework/` - phase-specific `GameMode`/`GameState`, asset manager, slot actors
- `Subsystems/` - gameplay services (run flow, spawning, sessions, loading, telemetry, etc.)
- `Characters/` - player and patient actors/controllers/states
- `GAS/` - abilities, tags, attribute sets, ASC wrapper
- `Interaction/` - machines, carryables, item placement, treatment actors
- `Environment/` - waiting areas, seats, anchors, exits, world actors
- `UI/` - CommonUI frontend, gameplay HUD/menu, machine UI, patient/reference UI, dev UI
- `Components/` - reusable player/world interaction components
- `Data/` - definitions and mapping assets (night shifts, upgrades, events, tuning, exam/treatment mappings)
- `Lobby/` - lobby character preview/catalog presentation actors
- `SaveGame/` - persisted local selection state
- `Telemetry/` - telemetry record types
- `Developer/` - developer-tool-facing types
- `Behavior/` - AI behavior tree tasks
- `Interfaces/` - loading screen, interaction, seating, gameplay events, etc.

## 4. Runtime Phase Flow

### 4.1 Phase Stack

The codebase still contains four phase implementations, but the **current player-facing flow bypasses the Lobby map** (Host/Join from main menu goes directly to Hub).

- **Frontend**
  - `AEMRFrontendGameMode`
  - `AEMRFrontendGameState` (extends `AEMRLobbyGameState`)
- **Lobby**
  - `AEMRLobbyGameMode`
  - `AEMRLobbyGameState`
- **Hub**
  - `AEMRHubGameMode`
  - `AEMRHubGameState` (extends `AEMRNightShiftGameState`)
- **NightShift**
  - `AEMRNightShiftGameMode`
  - `AEMRNightShiftGameState`

`DefaultEngine.ini` also confirms frontend/hub map usage:

- `GameDefaultMap=/Game/EmergencyRoom/Maps/FrontEndTestMap`
- `EditorStartupMap=/Game/EmergencyRoom/Maps/HubMap`

### 4.2 High-Level Flow (Current Runtime)

1. **Frontend / Main Menu** handles host/join entry points and presentation.
2. Players go **directly to Hub** (no active Lobby map step in current flow).
3. **Hub** initializes/restores run state, prepares NightShift offers, and runs upgrade voting.
4. **NightShift** runs spawning, exams, treatments, economy/reputation, overtime, special events, and telemetry capture.
5. NightShift completion writes summary/telemetry, updates run progression, then travels back to **Hub** (or frontend on session/end conditions).

## 5. Framework Layer (GameModes / GameStates)

### 5.1 GameModes (Authority Orchestration)

- `AEMRFrontendGameMode`
  - Handles frontend player login/logout and lobby slot assignment handoff.
- `AEMRLobbyGameMode`
  - Legacy/unused in current runtime map flow (code still present)
  - Handles lobby seat/slot assignment, kicking players, and travel to Hub.
  - Resets run progression for fresh sessions.
- `AEMRHubGameMode`
  - Server authority for run loop setup in hub.
  - Manages NightShift selection and **hub upgrade voting**.
  - Travels to selected NightShift map and handles end-session return flow.
- `AEMRNightShiftGameMode`
  - Server authority for NightShift runtime.
  - Starts runtime systems (spawning, treatment/exam integration, upgrades).
  - Handles overtime, failure states, special events, telemetry accumulation/publication.
  - Builds and publishes NightShift summary + telemetry snapshots before travel.

### 5.2 GameStates (Replicated Runtime State)

- `AEMRLobbyGameState`
  - Legacy/unused in current runtime map flow (code still present)
  - Replicated lobby slot assignments
  - Replicated lobby invite code
  - Lobby character catalog reference
- `AEMRFrontendGameState` (extends Lobby GameState)
  - Adds replicated frontend lobby hosting status
- `AEMRNightShiftGameState`
  - Central replicated run state shared by gameplay UI and systems
  - Team economy/reputation (via team ASC + attribute set)
  - Run phase / cycle / quota / selected NightShift
  - NightShift timers + overtime flags
  - NightShift summary + telemetry record
  - Hub decision stage + upgrade vote state
  - Active run upgrade tags/stacks
  - Session invite code and pending travel URL
  - Special event phase + UI/light presentation data
- `AEMRHubGameState` (extends NightShift GameState)
  - Reuses NightShift replicated state so Hub UI remains consistent
  - Adds hub slot registration/assignment behavior

Important implication: `AEMRHubGameState` inheriting from `AEMRNightShiftGameState` keeps a single replicated run/economy model across Hub and NightShift, rather than duplicating separate Hub-only state.

## 6. Subsystem Layer (Service Architecture)

The codebase now uses a broad subsystem-based service layer. Ownership/lifecycle is important.

### 6.1 GameInstance Subsystems (Cross-Map / Long-Lived)

- `UEMRRunProgressionSubsystem`
  - Authority-side cache of run progression state across level travel (Hub <-> NightShift)
  - Stores cycle indices, quota/economy snapshots, selected/next NightShifts, run upgrades, session invite code
- `UEMRRunRulesSubsystem`
  - Authority-only run rules evaluator
  - Initializes runs, configures cycles, handles end-of-night and end-of-cycle transitions
  - Loads `EMRRunRulesData` via asset manager
- `UEMRExamQueueSubsystem`
  - Server-side exam queueing, machine assignment, exam completion handling
  - Integrates pathology requirements and exam completion tags
- `UEMRTreatmentSubsystem`
  - Server-side treatment queue + bed assignment + patient locking/reward flow
  - Integrates treatment mappings, difficulty tuning, waiting seats, magic box
- `UEMRNavigationIntentSubsystem`
  - Bridges gameplay tag/intents to gameplay messaging/navigation behavior
- `UEMRLocalizationSubsystem`
  - Gameplay tag localization cache (`tag -> string-table/localization key`)
- `UEMRLoadingScreenSubsystem` (`UGameInstanceSubsystem` + `FTickableGameObject`)
  - Central loading screen orchestration
  - Aggregates `IEMRLoadingProcessInterface` producers
  - Blocks input and reacts to map load transitions
- `UEMRGameplayTelemetrySubsystem`
  - Writes local NightShift telemetry CSV data
  - Tracks session game numbering and test hooks
- `UEMRLobbySessionSubsystem` (`IEMRLoadingProcessInterface`)
  - Host/join/destroy online lobby session flow
  - Handles session delegates, travel/network failure, frontend/lobby presentation transitions
- `UEMRLobbyInviteCodeSubsystem` (`IEMRLoadingProcessInterface`)
  - Invite code generation/validation/search/join flow
  - Handles deferred joins, search/retry, fallback ports

### 6.2 LocalPlayer Subsystems (Per-Player UX / Frontend)

- `UEMRUIManagerSubsystem`
  - CommonUI primary layout creation/ownership
  - Widget stack push/remove (including async soft-class pushes)
  - Confirm/modal screen orchestration
- `UEMRLobbyFriendsSubsystem`
  - Friend list retrieval + invite sending
  - Portrait caching/polling for friend UI items
- `UEMRLobbyCharacterSelectionSubsystem`
  - Local character selection state and persistence
  - Applies selection to player state and syncs with lobby flow

### 6.3 World Subsystems (Map-Scoped World Services)

- `UEMRPatientPoolSubsystem`
  - Patient pooling / warm instances for runtime spawn flow
- `UEMRMagicBoxSubsystem`
  - World-level service for magic box interaction/treatment integration
- `UEMRSnackMachineSubsystem`
  - World-level snack machine coordination
- `UEMRToiletSubsystem`
  - World-level toilet interaction/slot coordination

### 6.4 Tickable World Subsystems (Runtime World Loops)

- `UEMRNightShiftSpawnSubsystem`
  - Tick-driven NightShift spawning pipeline
  - Spawn rate modifiers, player-count/difficulty multipliers, immediate requests
  - Staged automatic spawn work (hidden spawn -> setup -> reveal) with work budget
  - Debug info exposure for spawn diagnostics
- `UEMRSpecialEventLightSubsystem`
  - Tick-driven special-event light discovery and flicker presentation
  - Binds to NightShift GameState special-event phase changes

### 6.5 Subsystem Configuration Asset

`UEMRSubsystemConfig` (`Source/LOD/Public/Subsystems/EMRSubsystemConfig.h`) is now a key integration point and contains references to:

- Exam queue mappings
- Treatment queue mappings
- Pathology -> required exams
- Pathology -> treatments
- Exam completion mappings
- Pathology -> XRay/Ultrasound/CT targets
- Navigation intent mappings
- Difficulty tuning data
- Toilet config
- Special event definitions
- Runtime asset preloading hooks

This is significantly broader than the older architecture doc suggested.

## 7. Data & Asset Loading Architecture

### 7.1 Data-Driven Definitions (Key Assets)

Representative data assets in `Source/LOD/Public/Data/` include:

- `EMRNightShiftDefinition`
- `EMRRunRulesData`
- `EMRRunUpgradeDefinition`
- `EMRSpecialEventDefinition`
- `EMRDifficultyTuningData`
- `EMRToiletConfig`
- Exam/treatment/pathology mapping structures and target data (`XRay`, `Ultrasound`, `CT`)
- Localization/tag mapping tables

### 7.2 Asset Manager

`UEMRAssetManager` (`Framework/EMRAssetManager.h`) centralizes async loading/collection for:

- Patient definitions
- Economy system generics
- Subsystem config assets
- Run rules data

This manager is referenced by subsystems and game flow code to avoid direct scattered asset-loading patterns.

## 8. Gameplay Systems (Domain Breakdown)

### 8.1 Characters & Controllers

#### Player-side

- `AEMRPlayerCharacter`
  - Main in-world player pawn/character
  - Supports seating animation interface
- `AEMRPlayerController`
  - Gameplay input, interaction, team behavior hooks, UI triggers
- `AEMRHubPlayerController`
  - Hub-specific controller behavior
- `AEMRPlayerState`
  - GAS ownership and player-level replicated gameplay state
- Frontend controllers:
  - `AEMRFrontendPlayerController`
  - `AEMRFrontendLobbyPlayerController`

#### Patient-side

- `AEMRPatient`
  - AI-driven patient actor
  - Implements ability and interaction interfaces
- `AEMRAIController`
  - Patient AI controller
- `UEMRPatientData` / patient identity pool data
  - Data-driven patient setup and identity selection

Note: MetaHuman patient setups can involve multiple skeletal mesh components; gameplay actors that target patient meshes should not assume `GetMesh()` is always the correct animated mesh.

### 8.2 Environment & Waiting Flow

`Environment/` now contains more than static helpers; it includes active waiting/seat management actors and components:

- Waiting room, exam waiting, treatment waiting area actors
- Waiting manager components (`Exam`, `Treatment`, `WaitingRoom`)
- Waiting seat actors/components
- Patient entry points and pool anchors
- Hospital exits
- Snack machine and magic box world actors
- Toilet slots

These are used by spawning, exam queue, and treatment systems to move patients through the hospital pipeline.

### 8.3 Interaction & Machine Gameplay

`Interaction/` contains the interactable runtime actors and support components, including:

- Base machine abstraction (`EMRBaseMachine`)
- Reception, TreatmentBed, XRay, Ultrasound, CTScan, LabAnalyzer, Oxygen machine
- IV medication stand, item dispenser, coffee machine, overtime terminal, toilet cleaner
- Carryable and placement components (`Carryable`, `ItemPlacement`, `FixedPlacement`)
- Machine-related carry items (oxygen mask, lab analyzer tubes, coffee pitcher, etc.)

This layer is tightly coupled to GAS abilities and queue/treatment subsystems.

### 8.4 Exam/Treatment Pipeline

Current gameplay flow is driven by a combination of:

- `UEMRExamQueueSubsystem`
- `UEMRTreatmentSubsystem`
- `UEMRNightShiftSpawnSubsystem`
- Machine actors in `Interaction/`
- Waiting manager components in `Environment/`
- GAS abilities for machine use and treatment actions

The system is strongly data-driven via pathology -> exam/treatment mappings and exam completion mappings.

### 8.5 Special Events / Run Upgrades / Overtime

Newer run systems not reflected in the old architecture doc:

- **Special events**
  - Scheduled/phase-based runtime behavior in `AEMRNightShiftGameMode`
  - Replicated event state/presentation in `AEMRNightShiftGameState`
  - Lighting presentation in `UEMRSpecialEventLightSubsystem`
- **Run upgrades**
  - Hub upgrade vote flow in `AEMRHubGameMode`
  - Replicated active upgrade tags/stacks in `AEMRNightShiftGameState`
  - Upgrade application hooks in NightShift runtime
- **Overtime**
  - NightShift overtime state and multipliers on GameState
  - Reputation/patient departure handling in NightShift GameMode

## 9. Gameplay Ability System (GAS)

GAS remains a core integration mechanism and has expanded around machine gameplay and treatment actions.

Key pieces:

- `GAS/EMRTags.h` - central gameplay tags
- `GAS/EMRAbilitySystemComponent.h`
- Attribute sets:
  - `EMRPatientAttributeSet`
  - `EMRTeamAttributeSet`
- Abilities in `GAS/Abilities/`
  - Interaction and carrying (`Interact`, `PickItem`, `PlaceItem`, `UseCarriedObject`)
  - Machine UI/interaction (OpenMachineUI, machine-specific abilities)
  - Exam execution (`PerformXRay`, `PerformUltrasound`, `PerformCTScan`, `PerformLabAnalyzerTests`)
  - Treatment actions (oxygen, IV, splint/oral/cast variants, etc.)
  - Hub/NightShift actions (`SelectNightShift`, `StopNightShift`, watch toggle)

GAS is used on both:

- **PlayerState/Player** (player interactions)
- **NightShift team state** (`AEMRNightShiftGameState` via ASC + team attribute set)
- **Patients** (phase/exam/treatment tags and effects)

## 10. UI Architecture (CommonUI + Gameplay UI)

UI is now a large subsystem with multiple layers.

### 10.1 Common UI Infrastructure

- `UI/Common/Subsystems/EMRUIManagerSubsystem`
  - LocalPlayer subsystem for root layout + widget stacks
- `UI/Common/Screens/`
  - Game HUD and Game Menu layers
- Common widget contracts/interfaces for focus and activatable widgets

### 10.2 Frontend UI Stack

`UI/Frontend/` includes:

- `Core/` reusable CommonUI widgets (buttons, list entries, rotators, tabs, primary layout)
- `Data/` list item data objects and options data registries/helpers
- `Screens/`
  - Main menu
  - Lobby
  - Key remap / options / confirm screens
- `AsyncActions/` for soft-widget push flows
- `EMRGameUserSettings` (custom `UGameUserSettings`)
- Frontend player controller + frontend developer settings

### 10.3 Gameplay/Phase-Specific UI

- `UI/Hub/`
  - NightShift selection widgets
  - Hub upgrade vote widgets
  - Hub summary world widget
- `UI/Machines/`
  - Triage widgets
  - Treatment bed screen
  - Lab analyzer validation UI
  - Ultrasound widgets
- `UI/Interaction/`
  - Interactable names, item dispenser widgets
- `UI/Patient/`
  - Patient folder and patient UI controller
- `UI/Reference/`
  - Pathology reference paper/list UI
- `UI/Dev/`
  - Developer tools widget

There are still deprecated NightShift widgets (`DEPRECATEDEMRNightShift*`) present in the codebase.

## 11. Online / Session / Social Architecture

The project has substantially more online/session infrastructure than the older doc described. Some pieces still use `Lobby` naming/classes even though the current player flow goes from Main Menu directly to Hub.

Core pieces:

- `UEMRLobbySessionSubsystem`
  - Session host/join/destroy lifecycle
  - Map travel integration (frontend/lobby/hub)
  - Network/travel failure handling
- `UEMRLobbyInviteCodeSubsystem`
  - Invite code generation + session search/join via code
- `UEMRLobbyFriendsSubsystem`
  - Friend list retrieval and invite dispatch
- `AEMRLobbyGameState` / `AEMRFrontendGameState`
  - Lobby slots, invite code replication, frontend hosting state
- `Lobby/` actors
  - Character preview stage, display actor, character catalog
- `SaveGame/EMRLobbyCharacterSelectionSaveGame`
  - Local persistence for selected lobby character index

## 12. Loading Screen Architecture

Loading flow is not a single widget anymore; it is a coordinated subsystem pattern:

- `UEMRLoadingScreenSubsystem`
  - Tickable GameInstance subsystem that decides whether loading UI should be visible
  - Monitors map preload/postload
  - Can block input while loading
  - Tracks debug reasons
- `IEMRLoadingProcessInterface`
  - Implemented by systems that contribute loading reasons (e.g. session/invite flows)
- `IEMRLoadingScreenInterface`
  - Widget/actor contract for loading screen activation/deactivation callbacks
- `PreLoadScreen` module dependency in `LOD.Build.cs`

## 13. Telemetry, Debugging, and Tests

### 13.1 Telemetry

- `UEMRGameplayTelemetrySubsystem`
  - Local CSV telemetry writer for NightShift records
- `AEMRNightShiftGameMode`
  - Runtime telemetry accumulation (revenue, reputation, patient/exam/treatment counts, timings)
- `AEMRNightShiftGameState`
  - Replicates last telemetry record for UI/clients
- `Telemetry/EMRGameplayTelemetryTypes.h`
  - Shared record structs/types

### 13.2 Automation / Tests

There is active automation coverage in `Source/LOD/Private/Tests/`, including:

- `EMRCompleteGameFlowRunRulesTests.cpp`
- `EMRGameplayTelemetryTests.cpp`
- `EMRPatientFlowAllActionsTests.cpp`

The `specs/tests/` folder also contains scenario/test notes.

### 13.3 Developer / Debug Utilities

- `EMRLogMacros` (private logging helpers)
- `UI/Dev/EMRDeveloperToolsWidget`
- Various test/dev hooks in Hub/NightShift GameModes (force success/failure, rerolls, timing shortcuts)

## 14. Rendering / Platform Configuration (Relevant Architecture Context)

From `Config/DefaultEngine.ini` (important for performance/rendering assumptions):

- DX12 + SM6 targeted on Windows
- Lumen GI/reflections enabled (`r.DynamicGlobalIlluminationMethod=1`, `r.ReflectionMethod=1`)
- Virtual Shadow Maps enabled
- Ray tracing enabled
- Static lighting disabled (`r.AllowStaticLighting=False`)
- Mesh distance fields enabled
- MegaLights enabled for project

These settings are directly relevant when analyzing CPU vs GPU bottlenecks.

## 15. Build, Modules, and Plugins

### 15.1 Targets and Module

- `Source/LOD/LOD.Build.cs`
  - UE modules include `EnhancedInput`, GAS modules, `CommonUI`, `Niagara`, `GameplayMessageRuntime`, `OnlineSubsystem*`, `AdvancedSessions`, `ProximityVoiceRuntime`, `PreLoadScreen`
- `Source/LOD.Target.cs`
- `Source/LODEditor.Target.cs`

### 15.2 Plugin Footprint (Notable)

From `Moba.uproject`:

- Runtime-relevant:
  - `GameplayAbilities`
  - `OnlineSubsystem`, `OnlineSubsystemUtils`, `OnlineSubsystemSteam`, `OnlineSubsystemNull`
  - `CommonUI`
  - `ProximityVoice`
  - MetaHuman plugins (`MetaHuman`, `MetaHumanCharacter`, etc.)
- Editor/tooling:
  - `UnrealMCP`
  - `PythonScriptPlugin`
  - `EditorScriptingUtilities`
  - `PythonAutomationTest`
  - editor productivity plugins (BlueprintAssist, AutoSizeComments, ElectronicNodes)

## 16. Legacy Naming / Migration Notes

This project still contains legacy naming artifacts:

- Project file is `Moba.uproject`
- Gameplay module is `LOD`
- `DefaultEngine.ini` contains extensive `CoreRedirects` from older `Moba*` / `LOD*` names

Do not assume naming consistency between historical assets/classes and current EMR-prefixed gameplay code. Use the redirects and actual class paths in code as source of truth.

## 17. Practical Extension Points (Current)

When adding or modifying features:

- **Phase flow / travel / run loop**
  - `Framework/EMR*GameMode*`, `Framework/EMR*GameState*`
- **Cross-map gameplay services**
  - `Subsystems/` GameInstance subsystems (`RunProgression`, `RunRules`, `ExamQueue`, `Treatment`, `Session`, `Loading`, `Telemetry`)
- **World runtime behavior**
  - `Subsystems/` World / TickableWorld subsystems (`Spawn`, `PatientPool`, `SpecialEventLight`, etc.)
- **Machine gameplay**
  - `Interaction/` + corresponding GAS ability + machine UI widget
- **UI flows**
  - `UI/Common`, `UI/Frontend`, `UI/Hub`, `UI/Machines`
- **Data-driven gameplay**
  - `Data/` assets + `UEMRSubsystemConfig` + `UEMRAssetManager`
- **Online/social**
  - `EMRLobbySessionSubsystem`, `EMRLobbyInviteCodeSubsystem`, `EMRLobbyFriendsSubsystem`

## 18. Summary of What Changed Since the Old Doc

Compared to the previous version of this file, the architecture now clearly includes:

- Frontend phase and frontend-specific GameMode/GameState/UI stack
- Lobby session/invite/friends systems
- Loading screen subsystem + loading process interface pattern
- Telemetry subsystem and NightShift telemetry accumulation/publication
- Hub upgrade voting and replicated run upgrade state
- Special event runtime + lighting subsystem
- Expanded machine/treatment/exam pipeline and machine-specific UI/abilities
- LocalPlayer subsystems for UI and lobby character selection
- Automation tests in `Source/LOD/Private/Tests`
