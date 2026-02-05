# Feature: Fix special events

## Status: APPROVED

## Requirements

### Problem
Special Events are triggering, but the expected lighting mood change is not visible.
From the player's perspective, this makes the event feel broken or less impactful.

### What the Player Can Do
- When a Special Event becomes active, the lights designated for that event visibly switch to the configured event color/flicker style.
- The lighting change is visible during the event window and then returns to normal after the event ends.
- In multiplayer, players in the same match observe the same event-light behavior.
- If an event is active but no lights are eligible, gameplay still continues normally (no crash or stuck state).

### Acceptance Criteria
- During an active Special Event, designated event lights visibly change as authored.
- When the event ends, affected lights are restored to their original appearance.
- The behavior is consistent on host and connected clients.
- Diagnostics for this feature are always enabled and logged as warning/error level only.
- If event lights do not change, logs provide enough warning/error detail to identify the failure point (phase state, configured tag, matched lights count, and restore behavior).
- No regressions to existing Special Event scheduling, alert flow, or spawn behavior.

### Out of Scope
- Redesigning Special Event game design (timing, spawn multipliers, pathology weighting).
- Reworking watch alert UX/audio.
- Creating new Special Event content assets.
- Broad lighting system refactors outside the Special Event light behavior.

### Open Questions
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRSpecialEventLightSubsystem.cpp` - central runtime logic that finds tagged lights, applies flicker/color, and restores originals.
- `Source/LOD/Public/Subsystems/EMRSpecialEventLightSubsystem.h` - subsystem state and entry points for event-phase-driven light behavior.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - schedules/starts/ends Special Events and pushes presentation data (light tag/color/rate) into GameState.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - authoritative storage/replication of Special Event presentation fields consumed by clients.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - replicated Special Event getters/delegate used by listeners like the light subsystem.
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - authored Special Event fields including `FlickerLightTag`, `FlickerColor`, and flicker rate.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Engine/Private/Components/LightComponent.cpp` - confirms `SetIntensity` and `SetLightColor` are blocked when dynamic changes are not allowed.

### Existing Patterns
- Special Event lifecycle is server-authored in GameMode, then consumed client-side via replicated GameState.
- Light behavior is driven by `OnSpecialEventPhaseChanged` and local world iteration in a `UTickableWorldSubsystem`.
- Light selection currently supports both actor tags and component tags.
- Current diagnostics are minimal (single warning when no light is found), using `LogTemp`.
- UE light mutation APIs silently no-op on static/dynamic-blocked lights; current gameplay code does not expose this through diagnostics.

### Terminology
- **Special Event Phase**: None / Alert / Active / Completed lifecycle states.
- **FlickerLightTag**: the editor-authored tag used to select which map lights react to an event.
- **Tracked Lights**: light components cached by the subsystem for runtime color/intensity override.
- **Presentation Data**: replicated event display data (alert text + light tag/color/rate).

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRSpecialEventLightSubsystem.h` - add retry/state-tracking fields and helper methods for resilient active-phase refresh + diagnostics.
- `Source/LOD/Private/Subsystems/EMRSpecialEventLightSubsystem.cpp` - implement warning/error diagnostics, robust light discovery retries, and runtime guardrails for invalid/misconfigured lights.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - add warning diagnostics when presentation payload is invalid/incomplete at scheduling time.

### Data Structures
```cpp
// EMRSpecialEventLightSubsystem.h
private:
    struct FLightDiscoveryStats
    {
        int32 ActorsScanned = 0;
        int32 LightComponentsScanned = 0;
        int32 TaggedComponentsFound = 0;
        int32 DynamicMutableCount = 0;
        int32 DynamicBlockedCount = 0;
    };

    void RefreshFromRunState();
    void EvaluateActiveSpecialEventState(float DeltaTime);
    void StartFlicker(const FName& LightTag, const FLinearColor& FlickerColor, float FlickerRateHz);
    void StopFlicker();
    FLightDiscoveryStats RebuildTrackedLights(const FName& LightTag);

    float NoLightRetryIntervalSeconds = 1.0f;
    float NoLightRetryElapsedSeconds = 0.0f;
    bool bWarnedInvalidTagForActivePhase = false;
    bool bWarnedDynamicBlockedLights = false;
```

```cpp
// EMRSpecialEventLightSubsystem.cpp
DEFINE_LOG_CATEGORY_STATIC(LogSpecialEventLights, Log, All);

// Warning-only diagnostics examples (no verbose/info channel)
UE_LOG(LogSpecialEventLights, Warning,
    TEXT("[SpecialEventLights] Active phase but FlickerLightTag is None (EventId=%s)."),
    *RunState->GetActiveSpecialEventId().ToString());

UE_LOG(LogSpecialEventLights, Warning,
    TEXT("[SpecialEventLights] No tagged lights found (Tag=%s, ActorsScanned=%d, LightComponents=%d)."),
    *LightTag.ToString(), Stats.ActorsScanned, Stats.LightComponentsScanned);

UE_LOG(LogSpecialEventLights, Error,
    TEXT("[SpecialEventLights] Failed to restore %d tracked lights (invalid references)."),
    LostReferencesCount);

// Backed by UE 5.7 behavior: static lights reject SetIntensity/SetLightColor via AreDynamicDataChangesAllowed()
if (!LightComponent->AreDynamicDataChangesAllowed(/*bIgnoreStationary=*/true))
{
    ++Stats.DynamicBlockedCount;
    continue;
}
```

```cpp
// EMRNightShiftGameMode.cpp
if (EventDefinition.FlickerLightTag.IsNone())
{
    UE_LOG(LogTemp, Warning,
        TEXT("[SpecialEvent] Event '%s' has no FlickerLightTag; light flicker presentation will be skipped."),
        *EventDefinition.EventId.ToString());
}
```

### Implementation Steps
1. Add a dedicated diagnostics category in `EMRSpecialEventLightSubsystem.cpp` and keep all new diagnostics at Warning/Error severity.
2. Refactor light discovery to return `FLightDiscoveryStats` so warning/error logs can include actionable counts (actors scanned, light components scanned, tagged matches, dynamic-mutable count, dynamic-blocked count).
3. Add runtime evaluation path during active phase:
   - if phase is `Active` and flicker is not running, attempt `StartFlicker`,
   - if phase is `Active` but tracked lights are empty, retry discovery every `NoLightRetryIntervalSeconds`,
   - if phase is not `Active`, force `StopFlicker`.
4. Add a guardrail for invalid presentation data:
   - when phase is active and `FlickerLightTag == NAME_None`, emit one warning and avoid noisy per-frame spam.
5. Add dynamic-mutation diagnostics:
   - for each tagged light, gate tracking with `AreDynamicDataChangesAllowed(true)`,
   - when tagged lights are found but runtime mutation is blocked, warn once with counts and representative component names.
6. Keep restoration strict in `StopFlicker`; if tracked references are missing by cleanup time, emit an error with count.
7. In `AEMRNightShiftGameMode`, log a warning during event scheduling when `FlickerLightTag` is empty (always-on diagnostic breadcrumb before active phase starts).
8. Preserve current gameplay behavior (spawn/pathology/watch timeline) and scope code changes to light diagnostics + robust light activation only.

### WorldEvents
- **Publisher (server):** `AEMRNightShiftGameMode` sets replicated special-event phase/presentation data in `AEMRNightShiftGameState`.
- **Subscriber (client/local world):** `UEMRSpecialEventLightSubsystem` reacts to `OnSpecialEventPhaseChanged`.
- **New behavior:** while phase remains `Active`, the subsystem periodically re-evaluates light discovery to handle delayed actor/component availability and delayed presentation readiness.
- **No authority changes:** gameplay-authoritative state remains unchanged on server; this feature modifies client-side visual reaction and diagnostics only.

### Critical Constraints
- Do not change special-event scheduling semantics or timing authority (server remains source of truth).
- Do not add logs below Warning level for this feature (user requested warning/error-only diagnostics).
- Avoid per-frame warning spam: warning paths must be one-shot or retry-interval gated.
- Light diagnostics must never crash gameplay flow if tags are invalid or lights are missing.
- Restore pass must always run when exiting active phase/deinitializing subsystem.
- Never force light mobility changes at runtime; diagnostics must report authoring/runtime constraints instead.

### Edge Cases
- Active phase starts with `FlickerLightTag = None` -> warn once and skip flicker safely.
- Tagged lights exist but are static/dynamic-blocked -> warn with counts; continue event gameplay.
- Zero matches on first discovery due delayed map/light availability -> periodic retry while active.
- Phase exits while no lights were tracked -> no-op restore, no errors.
- Cached tracked components become invalid before restore -> emit error count, continue cleanup.

### Acceptance Criteria
- During active special event, correctly tagged/mutable lights visibly flicker with configured color/rate.
- On special-event end (or subsystem deinit), tracked lights restore original color and intensity.
- Host and clients can diagnose failures through warning/error logs without enabling verbose logging.
- Warning/error logs identify the exact failure stage: invalid tag, no matches, dynamic-blocked lights, or restore failures.
- Existing special-event gameplay flow remains unchanged.

---

## Assumptions
- [x] `UEMRSpecialEventLightSubsystem` is the single runtime owner of light flicker state for special events.
- [x] Current matching behavior should continue to support both actor tags and component tags.
- [x] UE 5.7 `ULightComponent::SetIntensity` and `SetLightColor` silently no-op when `AreDynamicDataChangesAllowed()` is false (notably static lights).
- [ ] At least some authored event lights in gameplay maps are runtime-mutable.
- [ ] Existing log collection pipeline (PIE/standalone/listen server) captures Warning/Error consistently for QA.

---

## Rejected Approaches

### Approach: Move all diagnostics to GameMode/GameState only
**Tried**: Centralize warnings on server where events are scheduled.  
**Failed because**: Most root causes (tag matching, light component mobility, runtime restore) only exist in local world light subsystem context.  
**Lesson**: Diagnostics must live where failure is observed (`UEMRSpecialEventLightSubsystem`), with a small breadcrumb in GameMode.

### Approach: Force tagged light mobility to Movable at runtime
**Tried**: Auto-convert incompatible lights when special event starts.  
**Failed because**: It mutates authored scene behavior at runtime and risks unintended rendering/perf side effects.  
**Lesson**: Keep runtime deterministic; report blocked lights clearly and require content-side authoring fix.

---

## Prototype Validation

### Round 1
**Tested**: Prototype design for active-phase retry logic and discovery-stat instrumentation on `EMRSpecialEventLightSubsystem` code paths.  
**Worked**: Existing subsystem structure already supports phase-driven refresh and can host retry timers without architecture changes.  
**Failed**: Runtime light-authoring constraints (actual map tags/mobility) cannot be proven in architect phase without playtest session.  
**Wrong Assumptions**: None confirmed yet.  
**Spec Changes**: Added retry-gated active-phase rediscovery and explicit blocked-light diagnostics.

### Round 2
**Tested**: UE 5.7 source validation for runtime light mutation (`ULightComponent::SetIntensity`, `SetLightColor`) and dynamic-change gating.  
**Worked**: Engine source confirms light updates are rejected when `AreDynamicDataChangesAllowed()` is false, explaining silent non-visual outcomes for static lights.  
**Failed**: Could not validate project map authoring distribution (how many tagged lights are static vs mutable) during architect pass.  
**Wrong Assumptions**: Initial assumption that mobility checks alone were sufficient; replaced by explicit dynamic-change gate checks.  
**Spec Changes**: Upgraded diagnostics from generic mobility wording to concrete dynamic-blocked detection with warning counts.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical plan focused on special-event light reliability and warning/error diagnostics.
- Added assumptions, rejected approach, and prototype validation round 1.

### v2
- Refined plan using UE 5.7 source behavior (`AreDynamicDataChangesAllowed`) to diagnose static-light no-op scenarios.
- Added rejected approach about runtime mobility mutation and prototype validation round 2.

---

## Blocker
