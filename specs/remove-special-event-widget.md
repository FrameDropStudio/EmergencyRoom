# Feature: Remove Special Event Widget

## Status: APPROVED

## Requirements

### Problem
During NightShift special events, the watch alert currently stays visible for the entire event duration. This reduces access to normal watch information after the event has already started.

### What the Player Can Do
- When a special event is incoming (alarm/pre-start warning phase), the player sees the special-event alert on the watch.
- As soon as the special event actually starts, the watch automatically stops showing the special-event alert and returns to normal watch information.
- While the event is active, the player can keep reading normal watch data (time, revenue, quota, reputation) without the special-event widget covering it.
- When the event ends, no stale special-event alert remains on the watch.

### Acceptance Criteria
- The watch special-event alert is visible only during the incoming warning phase before event start.
- At the exact transition to event start, the watch alert is removed and normal watch UI is restored.
- The watch alert does not remain visible during active event gameplay.
- Existing special-event alarm timing and event gameplay behavior remain unchanged.
- Behavior is consistent for all players in multiplayer sessions.

### Out of Scope
- Changing special-event selection, timing windows, or gameplay effects.
- Changing alarm audio behavior.
- Changing special-event light flicker behavior.
- Redesigning watch UI visuals beyond alert visibility timing.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - Current watch alert visibility logic; currently shows alert during both `Alert` and `Active`.
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` - Declares watch alert phase handlers and alert-active state.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Authoritative special-event phase transitions (`Alert` -> `Active` -> `Completed`) and alarm trigger timing.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated special-event phase API and delegate used by UI.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Replication/broadcast for phase changes and presentation data updates.
- `Source/LOD/Private/Subsystems/EMRSpecialEventLightSubsystem.cpp` - Existing pattern already treats flicker as `Alert`-only, useful consistency reference.
- `Source/LOD/Public/Data/EMRSpecialEventDefinition.h` - Special-event presentation/timing data model used by scheduling flow.

### Existing Patterns
- Server-side GameMode controls special-event timeline and writes phase into replicated GameState.
- UI and other presentation systems subscribe to `OnSpecialEventPhaseChanged()` from GameState.
- Watch widget switches between normal watch data and alert data based on special-event phase.
- Light flicker subsystem already limits alert presentation to `Alert` phase only.

### Terminology
- `Alert` phase: incoming warning window before special event starts.
- `Active` phase: special event is running.
- `Completed` phase: special event has ended.
- `Special event alert`: temporary watch presentation for incoming event warning.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - Restrict special-event watch alert visibility to the `Alert` phase only.

### Data Structures
No new replicated data, classes, delegates, RPCs, or asset contracts are required.

```cpp
// Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp
void UEMRPlayerWatchWidget::UpdateSpecialEventAlertState()
{
    AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
    if (!RunGS)
    {
        return;
    }

    const EEMRSpecialEventPhase Phase = RunGS->GetSpecialEventPhase();
    const bool bShouldShowAlert = Phase == EEMRSpecialEventPhase::Alert;
    ...
}
```

### Implementation Steps
1. In `UEMRPlayerWatchWidget::UpdateSpecialEventAlertState()`, change `bShouldShowAlert` so the watch alert is shown only when `Phase == EEMRSpecialEventPhase::Alert`.
2. Keep all existing non-alert cleanup/restoration behavior unchanged:
   - collapse `Text_AlertTitle` / `Text_AlertDescription`,
   - clear `bSpecialEventAlertActive`,
   - call `SetDefaultWatchDataVisible(true)` and `InitializeFromRunState()` when leaving alert mode.
3. Do not modify `AEMRNightShiftGameMode` special-event scheduling (`Alert -> Active -> Completed`) or `AEMRNightShiftGameState` replication/delegate flow.
4. Validate compilation for the touched watch widget source file.
5. Validate runtime behavior in PIE/multiplayer:
   - alert visible during incoming phase,
   - alert removed at event start (`Active`),
   - normal watch fields visible during active event.

### WorldEvents
- No gameplay-authoritative WorldEvent/state mutation is added or changed.
- Existing authoritative special-event phase publication remains:
  - Publisher: `AEMRNightShiftGameMode` via `RunGS->SetSpecialEventPhase(...)`.
  - Subscriber: `UEMRPlayerWatchWidget` via `OnSpecialEventPhaseChanged()`.
- This feature changes only local watch presentation logic on phase consumption.

### Critical Constraints
- Preserve server authority and replication model: no client-authored special-event state.
- Do not change special-event runtime effects (spawn multipliers/pathology weights) or alarm dispatch timing.
- Ensure watch alert is not shown in `Active` phase under any code path.
- Preserve existing fallback behavior for watch layouts with or without dedicated alert text bindings.

### Edge Cases
- `AlertLeadSeconds == 0`: alert phase can be very brief; widget may flash briefly or transition immediately to normal data when event starts.
- Player opens/updates watch while event already in `Active`: alert must not appear.
- Late-joining/reconnecting clients receiving replicated `Active` state must see normal watch data.
- Transition from `Alert` to `Active` must restore default fields without stale alert title/description.
- Phase reset to `None`/`Completed` (event end or shift cleanup) must leave watch in normal data mode.

### Acceptance Criteria
- Watch special-event alert appears during `Alert` phase.
- Watch special-event alert is hidden immediately when phase becomes `Active`.
- During `Active`, watch shows normal time/revenue/quota/reputation data.
- No change in special-event alarm timing or other special-event gameplay behavior.
- Modified code compiles successfully.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRNightShiftGameMode` reliably publishes `Alert` then `Active` using `SetSpecialEventPhase`, and the watch widget receives this via `OnSpecialEventPhaseChanged()` (validated by code trace + compile-backed prototype).
- [x] Existing non-alert branch in `UpdateSpecialEventAlertState()` correctly restores default watch content when `bSpecialEventAlertActive` was previously true (validated by code trace + prototype feasibility).
- [x] Watch alert visibility gating exists in a single code path (`UEMRPlayerWatchWidget::UpdateSpecialEventAlertState()`), so a one-line phase predicate change is sufficient (validated by codebase search in Architect pass 2).
- [ ] All runtime watch widget blueprints in use are wired compatibly with current optional alert bindings/fallback fields.
- [ ] Multiplayer PIE/session validation will confirm no visual race on late join or immediate alert->active transitions.

## Rejected Approaches

### Approach: Clear special-event presentation data in GameMode when phase becomes `Active`
**Tried**: Considered mutating `AEMRNightShiftGameState` presentation fields at event start so UI has no alert text to display.  
**Failed because**: It broadens server-side behavior for a UI-only requirement and increases coupling with other alert-phase consumers.  
**Lesson**: Keep this change local to watch presentation logic; phase already carries enough signal.

### Approach: Add new watch-specific replicated flag for “incoming alert visible”
**Tried**: Considered introducing additional replicated state to distinguish incoming alert from active event UI.  
**Failed because**: Existing `EEMRSpecialEventPhase` already expresses the required transition unambiguously.  
**Lesson**: Reuse current replicated phase model; avoid unnecessary network/state surface area.

## Prototype Validation

### Round 1
**Tested**: Temporary code edit in `UEMRPlayerWatchWidget::UpdateSpecialEventAlertState()` changing visibility condition to `Phase == Alert` only.  
**Worked**: Rider MCP targeted build for `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` succeeded, confirming compile-feasible minimal implementation.  
**Failed**: Runtime PIE verification was not executed during architecture pass.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Finalized single-file, phase-consumer-only implementation scope.

### Round 2
**Tested**: Fresh-pass revalidation with another temporary `Alert`-only predicate prototype plus codebase scan for duplicate/split watch alert visibility gates.  
**Worked**: Second Rider MCP targeted build succeeded; search confirmed the visibility decision is centralized in one function, preserving low-risk one-file implementation scope.  
**Failed**: Runtime/PIE multiplayer behavior still not exercised in architecture phase.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Locked final implementation to one functional condition change in `EMRPlayerWatchWidget.cpp` with no framework/replication/API changes.

## Changelog
- v0.1: Added full Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- v0.1-note: `specs/README.md` is not present in this repository; existing spec conventions from `specs/*.md` were followed.
- v0.2: Added Prototype Validation Round 2 and tightened assumptions around single-path visibility gating.
