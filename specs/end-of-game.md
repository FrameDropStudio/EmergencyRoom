
# Feature: End of game

## Status: APPROVED

## Requirements

### Problem
End-of-session flow is incomplete while the Final Mission is not being implemented yet. Players need a clear session outcome (win/lose), must not be able to continue interacting with run progression at session end, and must be returned to Lobby only when the session is actually over.

### What the Player Can Do
- If players complete the last NightShift of the last Cycle with quota met, they return to Hub and see an end-of-session "game won" result.
- If players fail to reach the current cycle quota at cycle end (including non-final cycles), they return to Hub and see an end-of-session "game lost" result.
- In both end-of-session outcomes, Hub Summary shows only Total Revenue + Quota plus an outcome message.
- In both end-of-session outcomes, the Hub tablet remains present in the world but shows no widget content.
- In both end-of-session outcomes, players cannot use the tablet (or any run-continuation flow) to continue the run.
- After a configurable delay, all players are returned together to Lobby.
- Automatic return to Lobby is only for end-of-session outcomes (win or lose), not for normal between-shift/between-cycle Hub returns.

### Acceptance Criteria
- Win path:
  - Last NightShift of last Cycle completed with quota met.
  - Players travel to Hub.
  - Summary displays Total Revenue, Quota, and win message.
  - Tablet exists but no widget is visible on it.
  - Players cannot continue run actions.
  - After configured delay, all players travel together to Lobby.
- Loss path:
  - Cycle ends without meeting quota.
  - Players travel to Hub.
  - Summary displays Total Revenue, Quota, and loss message.
  - Tablet exists but no widget is visible on it.
  - Players cannot continue run actions.
  - After configured delay, all players travel together to Lobby.
- Normal non-end-of-session Hub returns do not trigger auto-return-to-Lobby behavior.
- Win and loss messages are editable `FText` values.
- Return delay is editable.

### Out of Scope
- Final Mission content/gameplay.
- Balance changes to cycle/nightshift/quota systems.
- Broad redesign of Hub/Lobby UX outside this end-of-session result flow.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` - Determines authoritative end states (`MissionFinal`, `RunFinished`) and cycle failure/success rules.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Handles NightShift completion timing, run-state transition, summary publish, and travel to Hub.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated end-state and progression data used by Hub/UI logic.
- `Source/LOD/Private/Framework/EMRHubGameState.cpp` - Owns authoritative Hub slot assignment currently gated by run phase.
- `Source/LOD/Private/UI/Hub/EMRHubSummaryWorldWidget.cpp` - Current Hub Summary field rendering and state-driven refresh.
- `Source/LOD/Public/UI/Hub/EMRHubSummaryWorldWidget.h` - Current summary bindings to be adjusted for end-of-session display.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Central tablet state control (`UpdateHubTabletState`) including visibility and interaction gating.
- `Source/LOD/Private/Interaction/EMRHubTabletActor.cpp` - Tablet widget component initialization and interaction toggling.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - Existing authoritative group travel pattern.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Lobby map/session routing behavior.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Reference controller behavior when Lobby presentation is active.

### Existing Patterns
- Authoritative progression is server-side (GameMode/subsystems), clients react via replicated GameState.
- Group map travel is server-authoritative.
- Hub tablet behavior is already centralized through run-phase-driven character logic.
- Hub Summary is reactive to run/cycle/economy state via delegates.

### Terminology
- `Cycle`: Set of NightShifts with a quota target.
- `NightShift`: A playable shift.
- `Quota`: Cycle revenue target.
- `Hub`: Intermission map/phase.
- `MissionFinal`: Run won/final mission unlocked state.
- `RunFinished`: Run lost/ended state.

## User Feedback
- End-of-session Hub return currently leaves players unassigned to Hub slots (not seated like normal Hub entry).
- End-of-session automatic return to Lobby arrives on the map but does not present the Lobby screen widget.
- End-of-session result should also show the parent Border of `Text_EndOfSessionResult` (both visible in end-session mode).
- After end-of-session return to Lobby, starting a new game must not restore prior run end-state; next session must be a fully fresh run.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRHubGameMode.h`
  - Keep end-of-session travel config and add helper declaration for slot-assignment phase checks.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp`
  - Keep end-of-session delayed Lobby return behavior.
  - Fix seating flow by allowing slot assignment for end-of-session Hub phases (`MissionFinal`, `RunFinished`) in `PostLogin`, `AssignSlotsForExistingPlayers`, and `TryAssignPendingPlayers`.
- `Source/LOD/Public/Framework/EMRHubGameState.h`
  - Add helper declaration for slot-assignment eligibility based on run phase.
- `Source/LOD/Private/Framework/EMRHubGameState.cpp`
  - Fix authoritative `AssignSlotToPlayer` gating to allow slot assignment during end-of-session Hub phases.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp`
  - Ensure Lobby presentation on Lobby-map load even when `bPendingShowLobbyScreen` was not pre-set (end-of-session server-travel path).
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h`
  - Add private helper declaration for Lobby-map detection used by post-load presentation logic.
- `Source/LOD/Public/UI/Hub/EMRHubSummaryWorldWidget.h`
  - Add optional bind for end-session result parent border widget.
- `Source/LOD/Private/UI/Hub/EMRHubSummaryWorldWidget.cpp`
  - Drive border visibility in lockstep with end-session result text visibility.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp`
  - Reset run progression cached state when entering Lobby/starting a new lobby game so next `StartGame` always begins a fresh run.
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h`
  - Add private helper declaration for run progression reset in Lobby flow.

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRHubGameMode.h
UPROPERTY(EditDefaultsOnly, Category="EMR|Travel")
TSoftObjectPtr<UWorld> EndSessionLobbyLevel;

UPROPERTY(EditDefaultsOnly, Category="EMR|Travel", meta=(ClampMin="0.0"))
float EndSessionReturnDelaySeconds = 4.0f;

bool TravelToEndSessionLobbyLevel();
void ScheduleEndSessionReturnIfNeeded();
void HandleEndSessionReturnDelayElapsed();
bool IsRunPhaseEligibleForHubSlotAssignment(EER_RunPhase RunPhase) const;
```

```cpp
// Source/LOD/Public/Framework/EMRHubGameState.h
bool IsRunPhaseEligibleForHubSlotAssignment(EER_RunPhase RunPhase) const;
```

```cpp
// Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h
bool IsLobbyMapLoaded(const UWorld* LoadedWorld) const;
```

```cpp
// Source/LOD/Public/UI/Hub/EMRHubSummaryWorldWidget.h
UPROPERTY(meta = (BindWidgetOptional))
TObjectPtr<UBorder> Border_EndOfSessionResult = nullptr;
```

```cpp
// Source/LOD/Public/Framework/EMRLobbyGameMode.h
void ResetRunProgressionForFreshSession() const;
```

### Implementation Steps
1. Keep existing end-of-session delayed Lobby travel implementation in `AEMRHubGameMode` (no behavior expansion beyond end-of-session).
2. Add run-phase eligibility helper in `AEMRHubGameMode` and use it in:
   - `PostLogin`,
   - `AssignSlotsForExistingPlayers`,
   - `TryAssignPendingPlayers`.
   This must allow slot assignment in `Hub`, `MissionFinal`, and `RunFinished`.
3. Add matching eligibility helper in `AEMRHubGameState` and use it in `AssignSlotToPlayer` so end-of-session players can still be assigned/seated.
4. Keep end-of-session run phases unchanged (do not coerce to `Hub`) so progression remains locked while seating still works.
5. In `UEMRLobbySessionSubsystem`, extend `HandlePostLoadMap` to detect Lobby-map load and call `EnsureLobbyPresentation()` even when `bPendingShowLobbyScreen` is false.
6. Keep existing dedup behavior in `TryPushLobbyScreen` as the single guard against duplicate Lobby widgets.
7. Extend `UEMRHubSummaryWorldWidget` with optional `Border_EndOfSessionResult` binding and set it visible/collapsed together with `Text_EndOfSessionResult`.
8. In `AEMRLobbyGameMode`, reset `UEMRRunProgressionSubsystem` cached state on Lobby authority flow (`BeginPlay` and/or before `TravelToHubLevel` via `StartLobbyGame`) so a new lobby launch cannot restore previous run completion state.

### WorldEvents
- Existing replicated run-phase signal remains the source of truth:
  - Publisher: `AEMRNightShiftGameState`
  - Signal: `OnRunPhaseChanged(NewPhase, PreviousPhase)`
  - Subscribers:
    - `AEMRPlayerCharacter` (`UpdateHubTabletState`)
    - `UEMRHubSummaryWorldWidget` (`RefreshSummary`)
- Existing travel-intent signal remains used:
  - Publisher: `AEMRNightShiftGameState`
  - Signal: `PendingTravelURL` / `OnPendingTravelChanged`
  - Subscribers:
    - `AEMRPlayerCharacter` (tablet/interaction suppression)
    - `AEMRPlayerController` (Hub UI cleanup on travel)
- No new gameplay-authoritative state is added to clients outside existing replicated run phase/flags.

### Critical Constraints
- Auto-return to Lobby must trigger only for end-of-session states (`MissionFinal` or `RunFinished`), never for normal Hub returns.
- End-of-session return travel must be server-authoritative and move all players together.
- End-of-session Hub seating must behave like normal Hub entry (slot assignment + seated pawn), while run phase remains end-of-session.
- End-of-session Hub tablet behavior must keep actor visible while hiding its widget and disabling interaction.
- End-of-session summary must keep Total Revenue and Quota visible and hide other existing summary values.
- Editable message/delay variables must be exposed in C++ under `EMR` parent categories.
- Lobby screen must appear when players land on Lobby map from end-of-session auto-travel, matching normal lobby-entry UX.
- End-session result border and end-session result text must be shown together.
- Starting a new game from Lobby after an ended session must always start from a clean run state.

### Edge Cases
- Missing/invalid `EndSessionLobbyLevel` soft reference: fallback to known Lobby map path; if still invalid, log warning and do not crash.
- Zero delay: immediate Lobby travel on end-of-session Hub entry.
- Re-entering Hub while still in end-of-session state (travel failure/retry): timer should not stack duplicate travels.
- End-of-session result text block absent in widget BP (`BindWidgetOptional`): summary still works with required revenue/quota fields, message silently omitted.
- Pending travel already set by another flow: end-of-session timer path should respect current pending travel and avoid conflicting second travel attempt.
- Late-joining/rejoining players during end-of-session Hub phase must still receive slot assignment and seated state.
- Lobby map load without `bPendingShowLobbyScreen` flag must still present Lobby screen.
- `Border_EndOfSessionResult` may be absent in widget blueprint (`BindWidgetOptional`): end-session text behavior must continue without crashes.
- Resetting run progression state in Lobby should not break first-time lobby starts (empty-cache path remains valid).

### Acceptance Criteria
- End-of-session win (`MissionFinal`) returns to Hub, shows revenue+quota+win message, tablet has no visible widget, and returns all players to Lobby after configured delay.
- End-of-session loss (`RunFinished`) returns to Hub, shows revenue+quota+loss message, tablet has no visible widget, and returns all players to Lobby after configured delay.
- In both end-of-session outcomes, players cannot continue run progression through tablet interaction.
- Non-end-of-session Hub returns do not auto-travel to Lobby.
- In both end-of-session outcomes, players are assigned to Hub player slots and seated like normal Hub entry.
- After end-of-session auto-travel to Lobby, Lobby screen is visible without manual input.
- During end-of-session summary, both `Text_EndOfSessionResult` and its parent border are visible.
- Clicking `StartGame` in Lobby after a finished session leads to a fresh Hub run state (not `MissionFinal`/`RunFinished` restore).

## Assumptions
- [x] `AEMRNightShiftGameState::RunPhase` persists as `MissionFinal` / `RunFinished` after NightShift->Hub travel (validated by existing `HandleRestoredRunState` path + prototype flow).
- [x] Existing `ServerTravel(...?listen)` pattern from Hub/Lobby modes is suitable for moving all connected players together (validated by compile prototype and existing codebase pattern).
- [x] Hub seating flow currently fails in end-of-session because both `AEMRHubGameMode` and `AEMRHubGameState` gate slot assignment to `RunPhase == Hub` (validated by source inspection and runtime symptom).
- [ ] Calling `EnsureLobbyPresentation()` on Lobby-map post-load (without pending flag) is safe across host/client travel variants in this project.
- [ ] Resetting run progression cache from Lobby server flow does not interfere with any future "resume run" feature expectations.

## Rejected Approaches

### Approach: Force end-of-session state back to `Hub` phase
**Tried**: Considered coercing run phase to `Hub` after end-of-session to reuse all existing UI behavior.
**Failed because**: It risks reopening NightShift continuation flows (`PrepareNextNightShiftSelection`, Hub-only interaction assumptions) and weakens authoritative run semantics.
**Lesson**: Keep authoritative end-state phases explicit and branch UI/flow behavior from them.

### Approach: Travel directly from NightShift to Lobby (skip Hub)
**Tried**: Considered moving end-of-session players directly to Lobby for simplicity.
**Failed because**: Requirements explicitly require showing the Hub summary end-of-session result before Lobby return.
**Lesson**: Hub remains a required presentation step for end-of-session outcomes.

### Approach: Force slot assignment by changing run phase back to `Hub` only in Hub map
**Tried**: Considered mutating run phase on Hub entry just to satisfy existing slot-assignment checks.
**Failed because**: It re-enables hub-only progression assumptions and risks conflicting with end-of-session lock behavior.
**Lesson**: Slot eligibility should explicitly include end-of-session phases instead of mutating authoritative run phase semantics.

### Approach: Reset run state only on Hub `StartNewRun`
**Tried**: Considered relying solely on Hub-side initialization to overwrite stale state.
**Failed because**: Hub `BeginPlay` currently restores from progression cache before deciding to call `StartNewRun`, so stale end-state can short-circuit into restore path.
**Lesson**: Session reset must happen before next lobby-driven travel to Hub.

## Prototype Validation

### Round 1
**Tested**: Temporary implementation in `EMRHubGameMode`, `EMRHubSummaryWorldWidget`, `EMRHubTabletActor`, and `EMRPlayerCharacter` to validate delayed end-of-session Lobby return, summary mode switching, and tablet actor-visible/widget-hidden behavior.
**Worked**: Prototype compiled successfully using Rider `build_project` on all touched files; no API/ownership conflicts found for authority travel, run-phase gating, or widget visibility control.
**Failed**: Runtime PIE/session behavior was not executed in this architect pass, so timing/UX observations are unverified.
**Wrong Assumptions**: Architect setup expected `specs/README.md`, but the file does not exist in this repository.
**Spec Changes**: Added explicit fallback map handling, optional result text binding strategy, and non-stacking timer constraint to Technical Specs.

### Round 2
**Tested**: Re-prototyped with reduced coupling by controlling tablet widget visibility directly from `AEMRPlayerCharacter` via existing `AEMRHubTabletActor::GetTabletWidgetComponent()`, while keeping delayed end-of-session Lobby return in `AEMRHubGameMode` and summary end-state presentation in `UEMRHubSummaryWorldWidget`.
**Worked**: Prototype compiled successfully using Rider `build_project`; confirmed `EMRHubTabletActor` header/API changes are not required.
**Failed**: Runtime multiplayer behavior still not exercised in this phase.
**Wrong Assumptions**: Round 1 assumption that a dedicated tablet-actor API was needed proved false.
**Spec Changes**: Removed `EMRHubTabletActor` file modifications from the plan and kept tablet-widget visibility handling in `EMRPlayerCharacter` only.

### Round 3
**Tested**: Trace validation of Hub slot assignment pipeline (`PostLogin` -> `AssignSlotToPlayer` -> `AEMRHubPlayerSlot::SeatPawn`) for end-of-session phases.
**Worked**: Confirmed root cause is deterministic phase gating in both GameMode and GameState, and that `AEMRHubPlayerSlot` seating behavior is phase-agnostic once assignment occurs.
**Failed**: Runtime confirmation in PIE with multiplayer clients remains pending.
**Wrong Assumptions**: Previous spec assumed preserving end-of-session run phase would not impact slot assignment.
**Spec Changes**: Added explicit requirement and implementation steps to allow slot assignment during `MissionFinal`/`RunFinished`.

### Round 4
**Tested**: Trace validation of Lobby UI presentation path during post-load events in `UEMRLobbySessionSubsystem`.
**Worked**: Confirmed Lobby screen push is tied to `EnsureLobbyPresentation()` and currently skipped on end-of-session travel because `bPendingShowLobbyScreen` is not set in that path.
**Failed**: Runtime verification of all net-mode variants still pending.
**Wrong Assumptions**: Previous spec assumed existing `bPendingShowLobbyScreen` flow would cover end-of-session return travel.
**Spec Changes**: Added Lobby-map detection + forced presentation step in `HandlePostLoadMap`.

### Round 5
**Tested**: Trace validation of end-session summary widget visibility controls in `UEMRHubSummaryWorldWidget::RefreshSummary`.
**Worked**: Confirmed end-session text visibility is already toggled from run phase and can safely drive an optional border widget in the same branch.
**Failed**: Runtime visual verification of exact UMG hierarchy and naming remains pending.
**Wrong Assumptions**: Previous implementation assumed only text binding was needed for end-session result presentation.
**Spec Changes**: Added optional border binding and lockstep visibility handling requirement.

### Round 6
**Tested**: Trace validation of stale run restoration path (`AEMRLobbyGameMode::StartLobbyGame` -> Hub travel -> `AEMRHubGameMode::BeginPlay` -> `ApplyToGameState`).
**Worked**: Confirmed stale progression cache is the direct reason a new Lobby start can reopen an ended session state.
**Failed**: Runtime testing across all travel entry points still pending.
**Wrong Assumptions**: Previous implementation assumed local-flow reset in `UEMRLobbySessionSubsystem` would always execute on end-session return to Lobby.
**Spec Changes**: Added explicit run progression reset in Lobby authority flow before starting next game.

## Changelog
- `v0.1` (Architect Round 1)
  - Added complete Technical Specs, assumptions, rejected approaches, and prototype validation notes.
- `v0.2` (Architect Round 2)
  - Validated lower-coupling variant that avoids `EMRHubTabletActor` API changes.
  - Narrowed affected-file set and implementation steps accordingly.
- `v0.3` (Architect Round 3)
  - Incorporated developer feedback from implementation validation.
  - Added end-of-session Hub slot/seating corrections to Technical Specs.
- `v0.4` (Architect Round 4)
  - Added Lobby post-load presentation correction for end-of-session return.
  - Updated assumptions/rejected approaches with validated root causes.
- `v0.5` (Architect Round 5)
  - Added end-session result border visibility requirement and affected widget bindings.
- `v0.6` (Architect Round 6)
  - Added explicit Lobby-side progression reset for fully fresh sessions after end-of-game return.
