
# Feature: Special events

## Status: APPROVED

## Requirements

### Problem
Night Shifts feel too predictable. Players need occasional high-pressure incidents that change the tempo and case mix, while staying readable and shared by the whole team.

### What the Player Can Do
- The player starts a Night Shift as usual.
- On eligible higher-difficulty Night Shifts, one special event can occur during the shift.
- When the event is coming, every player sees a watch alert a few seconds before start:
  - normal watch text is replaced by an alert state,
  - event-specific warning text is shown,
  - warning audio/visual watch feedback is triggered.
- The alert is visible to players even if they are not actively looking at the watch.
- When the event starts, all players experience the same event at the same moment.
- During the event window:
  - patient arrival tempo changes,
  - patient pathology composition shifts according to event-defined weighted pathology choices.
- Event-designated map lights flicker red during the event.
- After the event ends, watch and map visuals return to normal and patient flow returns to baseline.

### Acceptance Criteria
- Exactly one special event can occur per Night Shift.
- Special events never trigger on Calm or Standard Night Shifts.
- Special events can trigger on Intensifying, Critical, and Catastrophic Night Shifts.
- Event start is synchronized for all players in the session (same event, same timing).
- Event pathology composition is designer-configurable with weighted pathologies.
- Event intensity/scalars are difficulty-tier aware and tunable.
- Watch alert appears before event start, is clearly readable, and is not gated by “looking at watch.”
- Tagged event lights flicker red for the full event duration and stop afterward.
- Event effects are fully cleaned up at event end.

### Out of Scope
- More than one event per Night Shift.
- Events on Calm or Standard Night Shifts.
- Reworking core Hub selection flow.
- Building cinematic sequences/cutscenes for events.
- Redesigning the full watch system outside event alert behavior.

### Open Questions
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - existing Night Shift authoring asset and spawn profile; likely authoring entry for special event definitions.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - server-authoritative spawn runtime controls and modifier toggles.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - current spawn runtime loop; event timing and event-driven pathology weighting will attach here.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - patient selection path where event pathology weighting can be applied.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - current weighted patient selection by difficulty; needs event-aware weighted override/merge.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - existing difficulty-scalar tuning asset pattern where event scaling should be added.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - replicated state/delegate hub for synchronized event timing and UI notifications.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - authoritative runtime ticking and replicated notifications (existing pattern: overtime).
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` - watch UI bindings and text fields to support alert mode.
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - runtime watch update logic where alert-state override behavior belongs.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - watch cue owner and local watch feedback integration point.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - existing watch cue execution path (overtime cue pattern).
- `Source/LOD/Public/GAS/EMRTags.h` - gameplay tag namespace for NightShift modifier/event tags and watch cue tags.

### Existing Patterns
- Night Shift gameplay authority is server-side, then replicated to all clients.
- Spawn pacing is queue/modifier driven and already supports tagged modifiers.
- Pathology composition is data-driven and weighted.
- Watch feedback uses replicated state + cue-trigger patterns.
- Runtime systems commonly use tags for category-based filtering and behavior selection.

### Terminology
- **Night Shift Definition**: selected run contract data asset.
- **Difficulty Tier**: Calm, Standard, Intensifying, Critical, Catastrophic.
- **Special Event**: one synchronized temporary gameplay incident during a Night Shift.
- **Weighted Pathologies**: selectable pathology entries with relative weights for event case mix.
- **Tagged Event Lights**: map lights identified by a custom tag for event flicker behavior.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRNightShiftDefinition.h` - add one data-driven Special Event definition per Night Shift (timing window, weighted pathologies, watch text, light-tag config).
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - add per-difficulty scalar maps for Special Event variables (spawn, pathology bias, duration, alert lead, flicker speed).
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - add replicated Special Event phase/state and delegates for UI/world listeners.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - replicate + broadcast Special Event state transitions.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - add authoritative Special Event runtime scheduler API/timer handles.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - schedule random event time, enforce difficulty gating, activate/deactivate event runtime effects.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - add runtime setter for event spawn multiplier.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - include event spawn multiplier in request-rate computation.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - add runtime event pathology weighting configuration API.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - blend event pathology weights into weighted patient selection while event is active.
- `Source/LOD/Public/Subsystems/EMRSpecialEventLightSubsystem.h` (new) - local visual subsystem to flicker tagged lights red while event is active.
- `Source/LOD/Private/Subsystems/EMRSpecialEventLightSubsystem.cpp` (new) - discover tagged lights, run flicker, restore original values.
- `Source/LOD/Public/UI/EMRPlayerWatchWidget.h` - add alert-state bindings + cached special-event state.
- `Source/LOD/Private/UI/EMRPlayerWatchWidget.cpp` - switch watch display to alert text during pre-alert/event and restore normal text afterward.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add delegate handle and cue trigger for Special Event alert.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - play watch alert cue for local player when event alert starts (without `bLookingAtWatch` gating).
- `Source/LOD/Public/GAS/EMRTags.h` - declare watch alert gameplay cue tag.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define watch alert gameplay cue tag.
- `Content/EmergencyRoom/UI/Gameplay/WBP_PlayerWatch.uasset` - add alert text state + moving red ring visual.
- `Content/EmergencyRoom/GAS/GameplayCues/Watch/GC_Watch_SpecialEventAlert.uasset` (new) - watch alert SFX/VFX cue asset.
- `Content/EmergencyRoom/Gameplay/NightShift/Data/.../DA_NightShift_*.uasset` - configure Special Event data on selected Night Shift assets.
- Night Shift map `.umap` assets - tag desired event lights with configured custom tag (actor tag and/or light component tag).

### Data Structures
```cpp
// EMRNightShiftDefinition.h
USTRUCT(BlueprintType)
struct FEMRWeightedPathologyEntry
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent", meta = (Categories = "EMR.Patient.Pathology"))
    FGameplayTag PathologyTag;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent", meta = (ClampMin = "0.0"))
    float Weight = 1.0f;
};

USTRUCT(BlueprintType)
struct FEMRNightShiftSpecialEventDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent")
    bool bEnabled = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent")
    FName EventId = NAME_None;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent")
    FText AlertTitle;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent")
    FText AlertDescription;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent", meta = (ClampMin = "0.0"))
    float StartWindowMinSeconds = 60.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent", meta = (ClampMin = "0.0"))
    float StartWindowMaxSeconds = 240.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent", meta = (ClampMin = "0.0"))
    float AlertLeadSeconds = 6.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent", meta = (ClampMin = "0.0"))
    float ActiveDurationSeconds = 90.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent", meta = (ClampMin = "0.0"))
    float BaseSpawnRateMultiplier = 1.25f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent", meta = (ClampMin = "0.0"))
    float NonMatchingPathologyWeight = 0.15f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent")
    TArray<FEMRWeightedPathologyEntry> WeightedPathologies;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent")
    FName FlickerLightTag = TEXT("EMR_SpecialEventLight");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|SpecialEvent")
    FLinearColor FlickerColor = FLinearColor::Red;
};

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift")
FEMRNightShiftSpecialEventDefinition SpecialEvent;
```

```cpp
// EMRDifficultyTuningData.h
UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|SpecialEvent")
float GetSpecialEventSpawnRateScalar(EEMRNightShiftDifficultyTier Difficulty) const;

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|SpecialEvent")
float GetSpecialEventPathologyWeightScalar(EEMRNightShiftDifficultyTier Difficulty) const;

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|SpecialEvent")
float GetSpecialEventDurationScalar(EEMRNightShiftDifficultyTier Difficulty) const;

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|SpecialEvent")
float GetSpecialEventAlertLeadScalar(EEMRNightShiftDifficultyTier Difficulty) const;

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty|SpecialEvent")
float GetSpecialEventLightFlickerRateScalar(EEMRNightShiftDifficultyTier Difficulty) const;
```

```cpp
// EMRNightShiftGameState.h
UENUM(BlueprintType)
enum class EEMRSpecialEventPhase : uint8
{
    None,
    Alert,
    Active,
    Completed
};

DECLARE_MULTICAST_DELEGATE_ThreeParams(
    FOnSpecialEventPhaseChanged,
    EEMRSpecialEventPhase /*NewPhase*/,
    FName /*EventId*/,
    float /*PhaseServerTimestamp*/);

UFUNCTION(BlueprintCallable, Category = "EMR|NightShift|SpecialEvent")
EEMRSpecialEventPhase GetSpecialEventPhase() const { return SpecialEventPhase; }

void SetSpecialEventPhase(EEMRSpecialEventPhase NewPhase, FName EventId, float PhaseServerTimestamp);
FOnSpecialEventPhaseChanged& OnSpecialEventPhaseChanged() { return SpecialEventPhaseChangedDelegate; }

UPROPERTY(ReplicatedUsing = OnRep_SpecialEventPhase, BlueprintReadOnly, Category = "EMR|NightShift|SpecialEvent", meta = (AllowPrivateAccess = "true"))
EEMRSpecialEventPhase SpecialEventPhase = EEMRSpecialEventPhase::None;

UPROPERTY(Replicated, BlueprintReadOnly, Category = "EMR|NightShift|SpecialEvent", meta = (AllowPrivateAccess = "true"))
FName ActiveSpecialEventId = NAME_None;

UPROPERTY(Replicated, BlueprintReadOnly, Category = "EMR|NightShift|SpecialEvent", meta = (AllowPrivateAccess = "true"))
float SpecialEventPhaseServerTimestamp = 0.0f;
```

```cpp
// EMRNightShiftSpawnSubsystem.h
UFUNCTION(BlueprintCallable, Category = "EMR|NightShift|Spawning")
void SetSpecialEventSpawnRateMultiplier(float Multiplier);
```

```cpp
// EMRPatientPoolSubsystem.h
void SetSpecialEventPathologyWeights(
    const TArray<FEMRWeightedPathologyEntry>& WeightedPathologies,
    float WeightScalar,
    float NonMatchingWeight);
void ClearSpecialEventPathologyWeights();

// Internal runtime state used by SelectPatientDataWeighted()
TMap<FGameplayTag, float> ActiveSpecialEventPathologyWeights;
float ActiveSpecialEventPathologyScalar = 1.0f;
float ActiveSpecialEventNonMatchingWeight = 1.0f;
bool bSpecialEventPathologyOverrideActive = false;
```

```cpp
// EMRNightShiftGameMode.h
struct FEMRSpecialEventRuntimeState
{
    bool bScheduled = false;
    bool bHasAlertStarted = false;
    bool bHasEventStarted = false;
    bool bHasEventEnded = false;

    FName EventId = NAME_None;
    float AlertStartSeconds = 0.0f;
    float EventStartSeconds = 0.0f;
    float EventEndSeconds = 0.0f;

    float EffectiveSpawnRateMultiplier = 1.0f;
    float EffectivePathologyWeightScalar = 1.0f;
    float EffectiveLightFlickerRateScalar = 1.0f;

    FTimerHandle AlertTimerHandle;
    FTimerHandle StartTimerHandle;
    FTimerHandle EndTimerHandle;
};
```

### Implementation Steps
1. Extend `UEMRNightShiftDefinition` with a single `FEMRNightShiftSpecialEventDefinition` payload and enforce “one event max per Night Shift” at data level.
2. Extend `UEMRDifficultyTuningData` with per-difficulty scalar maps for event variables; default Calm/Standard scalar values are 1.0 but runtime eligibility still hard-blocks those tiers.
3. Add replicated Special Event phase/event-id state in `AEMRNightShiftGameState`, plus delegate broadcast in `OnRep`.
4. In `AEMRNightShiftGameMode`, add authoritative scheduling:
   - skip if definition has no event or tier is Calm/Standard,
   - compute effective event values from base definition × difficulty scalars,
   - pick one random start timestamp in configured window,
   - queue alert/start/end timers,
   - clear all timers on Night Shift end/travel.
5. On event alert start (`Alert` phase):
   - publish GameState phase change,
   - let watch listeners switch to alert mode,
   - trigger local watch alert cue on each player.
6. On event active start (`Active` phase):
   - set spawn multiplier via `UEMRNightShiftSpawnSubsystem::SetSpecialEventSpawnRateMultiplier`,
   - set pathology weighting override in `UEMRPatientPoolSubsystem`,
   - activate tagged-light flicker through `UEMRSpecialEventLightSubsystem` (state-driven via GameState).
7. On event end:
   - clear spawn/pathology overrides to baseline,
   - stop and restore light flicker state,
   - return watch widget to normal content.
8. Add a new watch gameplay cue tag and cue asset for alert SFX.
9. Update `WBP_PlayerWatch` to expose alert title/text and moving red ring visual state; keep bindings optional-safe in C++.
10. Author data:
    - configure selected `DA_NightShift_*` assets with one special event,
    - tag map lights with the configured custom tag,
    - tune per-tier event scalars in `DifficultyTuning`.
11. Ensure `HandleNightShiftFinished`, `SetRunPhase` exit paths, and subsystem deinit paths all force-clear event runtime state (defensive cleanup).

### WorldEvents
- **Publisher:** `AEMRNightShiftGameMode` (server) mutates event phase through `AEMRNightShiftGameState::SetSpecialEventPhase(...)`.
- **Replicated state:** `AEMRNightShiftGameState` replicates phase, event id, and phase timestamp to all clients.
- **Subscribers:**
  - `UEMRPlayerWatchWidget` subscribes to `OnSpecialEventPhaseChanged()` to swap watch text/visual state.
  - `AEMRPlayerCharacter` subscribes to the same delegate to execute `GameplayCue.EMR.Watch.SpecialEventAlert` locally at alert start.
  - `UEMRSpecialEventLightSubsystem` reads replicated phase and applies local map light flicker while phase is `Active`.
- **Spawn/Pathology mutation flow (server-only):**
  - GameMode calls `UEMRNightShiftSpawnSubsystem::SetSpecialEventSpawnRateMultiplier`.
  - GameMode calls `UEMRPatientPoolSubsystem::SetSpecialEventPathologyWeights`.
  - Both are reset by GameMode when event ends or shift stops.

### Critical Constraints
- Special Event timeline is server-authoritative; clients must never roll their own random schedule.
- Exactly one event per Night Shift; no overlap/chaining.
- Event eligibility must return false for `Calm` and `Standard` regardless of data content.
- Spawn/pathology overrides must apply only during `Active` phase and always reset on end/travel.
- Watch alert cue must not depend on `bLookingAtWatch`; alert state remains visible whenever watch UI is shown.
- Light flicker is visual-only on clients; no gameplay logic depends on light flicker state.
- Any new editor-exposed properties must remain under parent category `EMR` for consistency.

### Edge Cases
- Invalid time window (`Min > Max`, window outside shift duration): clamp to a safe, deterministic range before randomization.
- Event data enabled but `WeightedPathologies` empty: keep spawn-rate modifier but skip pathology reweighting and warn once.
- No matching patient data for weighted pathologies: fall back to baseline weighted selection (no hard lock, no zero-weight pool).
- Late-joining clients during alert/active phase: replicated phase drives immediate correct watch/light state without replaying old phases.
- Map contains no lights with configured tag: event continues without flicker and logs a warning once.
- Shift ends early (failure/travel/overtime-stop): timers and overrides are cleared in shutdown path to avoid leakage into next run.

### Acceptance Criteria
- Night Shifts in `Intensifying`, `Critical`, and `Catastrophic` can run exactly one Special Event; `Calm` and `Standard` never do.
- Event timing is randomized inside configured window but synchronized across all players in the match.
- During alert phase, watch shows alert title/text + ring visual state and plays cue for each local player.
- During active phase, spawn rate and pathology composition measurably diverge from baseline configuration.
- Tagged map lights flicker red while active and revert to their original values afterward.
- Ending the Night Shift at any point leaves no active event multiplier, pathology override, watch alert latch, or light override.

---

## Assumptions
- [x] `EEMRNightShiftDifficultyTier` already cleanly supports eligibility gating for Intensifying/Critical/Catastrophic.
- [x] `UEMRPatientData::GetPathologies()` provides enough data to compute weighted event pathology bias per patient asset.
- [x] Tagged light discovery using actor/component tags is feasible with existing runtime world iteration.
- [ ] `WBP_PlayerWatch` can be updated with alert text + ring visuals without breaking existing watch bindings.
- [ ] A watch alert gameplay cue asset can be authored and mapped to the new gameplay cue tag.
- [ ] Designers can consistently tag intended flicker lights in Night Shift maps.

---

## Rejected Approaches

### Approach: Reuse only `FEMRNightShiftSpawnModifier` + curves
**Tried**: Model Special Event as just another SpawnModifier and toggle it.  
**Failed because**: It only changes request rate; it cannot express one-time alert timeline, pathology weighting, or map/watch presentation requirements.  
**Lesson**: Special Event needs a dedicated runtime state machine, not only spawn-rate curves.

### Approach: Client-side random event scheduling
**Tried**: Let each client compute random event start from definition window locally.  
**Failed because**: This desynchronizes start moments and violates “same event, same moment” in co-op.  
**Lesson**: Event schedule must be produced once on server and replicated.

---

## Prototype Validation

### Round 1
**Tested**: Prototyped pathology-bias computation against `UEMRPatientData::GetPathologies()` and tagged-light collection using actor/component tags.  
**Worked**: Existing patient/pathology API and light-tag iteration support the planned weighting and light discovery approach.  
**Failed**: Runtime behavior in PIE/network session not executed during this architect pass.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: Added explicit non-matching pathology fallback and actor/component tag support for light selection.

### Round 2
**Tested**: Prototyped schedule clamping logic for event timeline (min/max start, alert lead, active duration) and explicit difficulty-eligibility predicate.  
**Worked**: Clamped timeline math prevents invalid windows and preserves one-event semantics within shift duration.  
**Failed**: Build tooling reports limited diagnostics output; no gameplay-level runtime validation in this phase.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: Added strict Calm/Standard runtime gate and explicit clamping edge-case rules.

---

## Changelog

### v0
- Initial draft

### v1
- Added full Technical Specs, assumptions, rejected approaches, and prototype validation rounds.

### v2
- Added concrete replicated GameState fields, explicit GameMode runtime-state struct, and defensive cleanup step.

---

## Blocker
