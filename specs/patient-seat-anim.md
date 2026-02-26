# Feature: Patient seat anim

## Status: APPROVED

## Requirements

### Problem
Patients can be routed to seats/toilets in several gameplay contexts, but their visual state does not reliably communicate “I am seated now” at the correct moment. This can make patients appear wrong (standing when they should be sitting, or visually “seated” too early before arrival), and can look inconsistent across players in multiplayer.

### What the Player Can Do
The player can see patients:
- Walk normally toward their assigned destination.
- Only switch into a seated pose once they actually arrive at the seat/toilet location.
- Use a context-specific seated loop for each seated context (separate contexts, even if some reuse the same asset initially):
- Waiting room seat
- Exam waiting seat
- Treatment waiting seat
- Toilet
- Return to a standing/moving state when they are called, leave the seat, or finish using the toilet.

In multiplayer, all players observe the same seated vs standing patient state and the same seated context selection.

### Acceptance Criteria
- A patient is not visually treated as seated when a seat is only reserved; the seated visual state starts only after actual arrival at the destination.
- Seated animation context is tracked separately for:
- Waiting room seating
- Exam waiting seating
- Treatment waiting seating
- Toilet usage
- Seated pose selection is context-driven (not one fixed seated animation for every case).
- Patients remain in a looping seated pose while seated, and do not rely only on one-shot transition animations.
- Optional sit/stand transition montages may be used, but seated behavior still works when those montages are not assigned.
- If a context-specific seated loop is missing, the system falls back to one default seated loop (instead of breaking).
- When a patient leaves a seat/toilet and resumes routing, the seated visual state is cleared and locomotion visuals resume.
- Seated/standing state and seated context selection are consistent for remote clients (multiplayer-visible).

### Out of Scope
- Creating/finalizing all animation assets for every context (the feature should support assignment/use of them).
- Reworking patient queueing, reservation, or routing logic beyond what is needed to trigger/clear seated visuals at the correct time.
- Expanding to non-seated machine-specific patient animations (e.g., scan table workflows) unless needed as a shared pattern reference.

### Open Questions (if any)
None (resolved: separate contexts + default seated fallback)

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Public/Interfaces/EMRSeatedAnimationInterface.h` - Existing seat-animation tag interface already used by player seating.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Player has replicated seated state/tag fields and seating API that can be mirrored for patients.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Player replication (`bIsSeated`, `SeatedAnimationTag`) and OnRep behavior show the established pattern.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Player AnimInstance exposes `IsSeated`, `SeatedAnimationTag`, `SeatedAnimationMap`, `ActiveSeatedAnimation`.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Player AnimInstance reads seated state from character and selects loop from a tag-to-animation map with default fallback.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Patient currently does not expose seated state/tag or seated animation interface.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Patient replication list and `ResetForPooling()` are likely places to add/reset seated state.
- `Source/LOD/Private/Characters/Patient/EMRPatientAnimInstance.h` - Patient AnimInstance is currently locomotion-only (no seated state/tag/map support yet).
- `Source/LOD/Private/Characters/Patient/EMRPatientAnimInstance.cpp` - Patient AnimInstance update loop is the clean extension point for seated loop selection.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.cpp` - Waiting-seat flow reserves/chooses seat and sends navigation intent before arrival (important timing distinction).
- `Source/LOD/Public/Environment/EMRWaitingSeatComponent.h` - Waiting seat component already tracks `Free/Reserved/Occupied` states.
- `Source/LOD/Private/Environment/EMRWaitingSeatComponent.cpp` - `ReserveSeat`, `OccupySeat`, `ReleaseSeat`, `ClearSeat` define seat state transitions.
- `Source/LOD/Private/Behavior/Tasks/EMRBTTask_SnapToTarget.cpp` - Final arrival snap point after movement success; likely hook for “arrived, now seated” logic.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Waiting room manager reserves/releases seats and calls patients; release path is a likely “clear seated” trigger.
- `Source/LOD/Private/Environment/EMRExamWaitingManagerComponent.cpp` - Exam waiting manager uses the same seat reservation/release pattern.
- `Source/LOD/Private/Environment/EMRTreatmentWaitingManagerComponent.cpp` - Treatment waiting manager uses the same seat reservation/release pattern.
- `Source/LOD/Public/Subsystems/EMRToiletSubsystem.h` - Toilet subsystem owns toilet trip state and exposes `NotifySlotArrival`.
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp` - Toilet trip starts movement, marks in-toilet on arrival, and returns patient to waiting seat afterward.
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - Toilet slot detects actual patient arrival via overlap (`HandleUseTriggerOverlap`) and calls `NotifySlotArrival`.
- `Source/LOD/Public/Subsystems/EMRNavigationIntentSubsystem.h` - Navigation intent message includes message tag, target actor, and target transform (useful for arrival-context tracking).
- `Source/LOD/Private/Characters/Patient/EMRAIController.cpp` - Patient AI receives navigation intents and writes blackboard target/location/rotation consumed by behavior tree.
- `Source/LOD/Public/GAS/EMRTags.h` - Seat-animation tag namespace exists and currently appears player-focused.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Current seat animation tag definitions (`Hub`, `Reception`, `XRay`) indicate likely tag expansion work for patient seated contexts.

### Existing Patterns
- Player seating pattern: character owns replicated seated state + animation tag, AnimInstance reads it every tick, selects seated loop from a tag-to-animation map, falls back to a default seated loop.
- Patient navigation pattern: gameplay events / subsystems broadcast navigation intents through Gameplay Message Subsystem, AI controller updates blackboard, behavior tree handles movement + final snap.
- Waiting seat flow distinguishes reservation from occupancy (`Reserved` vs `Occupied`), so visual seating should not be tied to reservation.
- Toilet flow has an explicit authoritative arrival callback (`NotifySlotArrival`) triggered by server overlap on the toilet slot.
- Waiting/exam/treatment managers release seats when patients are called or rerouted, which are natural hooks for clearing seated state.

### Terminology
- `Waiting seat` = `UEMRWaitingSeatComponent` used across waiting room, exam waiting, and treatment waiting flows.
- `MoveToSeat` = gameplay ability trigger/event used to route patients toward an assigned waiting seat.
- `MoveToWaitingSeat` / `MoveToBathroom` = navigation intent message tags used by AI routing.
- `Snap To Target` = behavior tree task that finalizes patient placement/rotation at destination after movement.
- `SeatAnimation` tags = gameplay tags used by AnimBP/AnimInstance to choose seated animation variants.

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h`
  - Add patient seated-context gameplay tag declarations under `EMRTags::SeatAnimation` (waiting room, exam waiting, treatment waiting, toilet).
- `Source/LOD/Private/GAS/EMRTags.cpp`
  - Define the new patient seated-context gameplay tags.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h`
  - Add replicated seated state (`bIsSeated`) and replicated seated animation tag (`SeatedAnimationTag`), implement `IEMRSeatedAnimationInterface`, and expose seated-state APIs.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp`
  - Replicate seated fields, implement setters/getters/OnRep handlers, and reset seated state in pooling reset path.
- `Source/LOD/Private/Characters/Patient/EMRPatientAnimInstance.h`
  - Add seated animation runtime fields (`IsSeated`, `SeatedAnimationTag`, `DefaultSeatedAnimation`, `SeatedAnimationMap`, `ActiveSeatedAnimation`).
- `Source/LOD/Private/Characters/Patient/EMRPatientAnimInstance.cpp`
  - Read seated state/tag from patient and resolve seated loop with default fallback.
- `Source/LOD/Private/Behavior/Tasks/EMRBTTask_SnapToTarget.cpp`
  - On successful arrival snap, detect waiting-seat targets, mark seats occupied, resolve waiting-seat context, and set patient seated state/tag.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp`
  - Clear patient seated state when releasing/calling/removing waiting-room seats.
- `Source/LOD/Private/Environment/EMRExamWaitingManagerComponent.cpp`
  - Clear patient seated state when releasing exam-waiting seats.
- `Source/LOD/Private/Environment/EMRTreatmentWaitingManagerComponent.cpp`
  - Clear patient seated state when releasing treatment-waiting seats.
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp`
  - Clear seated state when patient leaves for toilet / leaves toilet, and set toilet seated context on authoritative toilet arrival.

### Data Structures
```cpp
// Source/LOD/Public/GAS/EMRTags.h
namespace EMRTags::SeatAnimation
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(PatientWaitingRoom);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(PatientExamWaiting);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(PatientTreatmentWaiting);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(PatientToilet);
}
```

```cpp
// Source/LOD/Private/GAS/EMRTags.cpp
namespace EMRTags::SeatAnimation
{
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(PatientWaitingRoom, "EMR.SeatAnimation.PatientWaitingRoom", "Patient seated loop for waiting room seats");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(PatientExamWaiting, "EMR.SeatAnimation.PatientExamWaiting", "Patient seated loop for exam waiting seats");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(PatientTreatmentWaiting, "EMR.SeatAnimation.PatientTreatmentWaiting", "Patient seated loop for treatment waiting seats");
    UE_DEFINE_GAMEPLAY_TAG_COMMENT(PatientToilet, "EMR.SeatAnimation.PatientToilet", "Patient seated loop while using toilet");
}
```

```cpp
// Source/LOD/Public/Characters/Patient/EMRPatient.h
UCLASS()
class LOD_API AEMRPatient : public ACharacter, public IAbilitySystemInterface, public IEMRInteractableInterface, public IEMRSeatedAnimationInterface
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "EMR|Movement")
    void SetIsSeated(bool bInIsSeated);

    UFUNCTION(BlueprintPure, Category = "EMR|Movement")
    bool IsSeated() const { return bIsSeated; }

    UFUNCTION(BlueprintCallable, Category = "EMR|Movement")
    void SetSeatedAnimationState(bool bInIsSeated, const FGameplayTag& InSeatedAnimationTag);

    UFUNCTION(BlueprintCallable, Category = "EMR|Movement")
    void ClearSeatedAnimationState();

    UFUNCTION(BlueprintPure, Category = "EMR|Movement")
    FGameplayTag GetSeatedAnimationTag() const { return SeatedAnimationTag; }

    virtual void SetSeatedAnimationTag_Implementation(const FGameplayTag& InTag) override;
    virtual FGameplayTag GetSeatedAnimationTag_Implementation() const override;

private:
    UFUNCTION()
    void OnRep_IsSeated();

    UFUNCTION()
    void OnRep_SeatedAnimationTag();

    UPROPERTY(ReplicatedUsing = OnRep_IsSeated, VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsSeated = false;

    UPROPERTY(ReplicatedUsing = OnRep_SeatedAnimationTag, VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
    FGameplayTag SeatedAnimationTag;
};
```

```cpp
// Source/LOD/Private/Characters/Patient/EMRPatientAnimInstance.h
UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
bool IsSeated = false;

UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
FGameplayTag SeatedAnimationTag;

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion")
TObjectPtr<UAnimSequenceBase> DefaultSeatedAnimation = nullptr;

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion")
TMap<FGameplayTag, TObjectPtr<UAnimSequenceBase>> SeatedAnimationMap;

UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
TObjectPtr<UAnimSequenceBase> ActiveSeatedAnimation = nullptr;
```

```cpp
// Source/LOD/Private/Behavior/Tasks/EMRBTTask_SnapToTarget.cpp (private helpers in cpp)
static FGameplayTag ResolvePatientWaitingSeatAnimationTag(const UWorld* World, const AEMRPatient* Patient, const UEMRWaitingSeatComponent* Seat);
static void ApplyPatientWaitingSeatArrival(AActor* TargetActor, APawn* ControlledPawn);
```

```cpp
// Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp
// On authoritative toilet arrival:
Patient->SetSeatedAnimationState(true, EMRTags::SeatAnimation::PatientToilet);

// When leaving a seat/toilet to move again:
Patient->ClearSeatedAnimationState();
```

### Implementation Steps
1. Add patient seating gameplay tags in `EMRTags` for the four patient seated contexts.
2. Extend `AEMRPatient` with replicated seated state + seated animation tag and implement `IEMRSeatedAnimationInterface` for tag access.
3. Reset patient seated state in `AEMRPatient::ResetForPooling()` to prevent stale seated visuals when pooled actors are reused.
4. Extend `UEMRPatientAnimInstance` to mirror the player seating pattern:
   - Read `IsSeated` and `SeatedAnimationTag` from `AEMRPatient`
   - Resolve `ActiveSeatedAnimation` from `SeatedAnimationMap`
   - Fallback to `DefaultSeatedAnimation` when tag lookup fails
5. In `UEMRBTTask_SnapToTarget`, add a post-success arrival hook (instant snap branch + lerp completion branch) that:
   - Detects whether `TargetActor` contains a `UEMRWaitingSeatComponent`
   - Validates the seat is still assigned to the arriving patient via manager lookup
   - Calls `Seat->OccupySeat(Patient)`
   - Resolves seated context tag (`WaitingRoom`, `ExamWaiting`, `TreatmentWaiting`) by checking which manager currently maps the patient to the seat
   - Sets patient seated state/tag only after successful arrival snap
6. In each waiting manager release path (`WaitingRoom`, `ExamWaiting`, `TreatmentWaiting`), clear seated state for the releasing/occupying patient before the seat is cleared so visual state resets when the patient leaves.
7. In `UEMRToiletSubsystem`:
   - Clear seated state when a patient starts walking to a toilet (`StartToiletTrip`)
   - Set toilet seated context on authoritative arrival (`NotifySlotArrival`)
   - Clear seated state again when toilet usage ends and the patient leaves (`FinishToiletTrip`) before routing back to a waiting seat
8. Add warnings/logging for stale/unresolved waiting-seat arrivals:
   - If the seat is no longer assigned to the arriving patient, skip `OccupySeat` and skip seated-state mutation.
   - If the patient is validly seated but the AnimBP map lacks the context tag, rely on `DefaultSeatedAnimation` fallback.
9. Validate with file-scoped build for touched files during development and full project build before completion.

### WorldEvents
- No new gameplay events or Gameplay Message channels are introduced.
- Existing routing events/messages remain the trigger path:
  - `EMRTags::Abilities::MoveToSeat` gameplay event for waiting seat routing
  - `EMRTags::GMS::AI::Navigation::MoveToWaitingSeat` gameplay message for waiting seat movement
  - `EMRTags::GMS::AI::Navigation::MoveToBathroom` gameplay message for toilet movement
- New state mutations are server-authoritative and occur at concrete runtime hooks:
  - `UEMRBTTask_SnapToTarget` on successful waiting-seat arrival (`Seat->OccupySeat(...)`, patient `bIsSeated = true`, patient `SeatedAnimationTag = context tag`)
  - Waiting manager `ReleaseSeat(...)` / `ReleaseSeatForPatient(...)` when leaving a waiting seat (patient seated state cleared)
  - `UEMRToiletSubsystem::NotifySlotArrival(...)` (patient seated state set to toilet context)
  - `UEMRToiletSubsystem::StartToiletTrip(...)` and `FinishToiletTrip(...)` (patient seated state cleared when leaving)

### Critical Constraints
- All seated-state mutations for patients must be server-authoritative (`HasAuthority()` paths only); clients only consume replication.
- Waiting-seat seated state must not be set at reservation time; it must be set only after successful arrival snap.
- Waiting seat reservation semantics must remain intact (`Reserved` before arrival, `Occupied` on arrival).
- The feature must not require new Behavior Tree / Blackboard asset edits (code-only integration preferred for this scope).
- Patient AnimBP must remain functional even when no context-specific loop is assigned for a tag (default seated fallback required).
- Editor-exposed patient AnimInstance seated variables/map should remain under `EMR`-prefixed categories if moved/exposed beyond current `Locomotion` usage during implementation.

### Edge Cases
- Patient receives a new routing intent before reaching a previously reserved waiting seat.
  - Arrival hook must verify the seat is still the patient’s assigned seat before marking it occupied/seated.
- Waiting seat context cannot be resolved on arrival (unexpected manager mismatch or stale target).
  - Treat as stale/invalid arrival: warn and skip seat occupancy + seated-state mutation rather than forcing a possibly wrong seated state.
- Toilet arrival overlap fires more than once.
  - Existing toilet subsystem guards (`bInToilet`) prevent duplicate start behavior; seated-state set should remain idempotent.
- Patient is pooled/reset while seated.
  - `ResetForPooling()` must clear seated state/tag to avoid reuse artifacts.
- Context-specific animation missing in patient AnimBP map.
  - `DefaultSeatedAnimation` plays instead of failing/using null sequence.
- Lerp snap and instant snap branches both need the same arrival seating hook.
  - Arrival logic must be shared to avoid branch-specific behavior drift.

### Acceptance Criteria
- Patient `bIsSeated` and `SeatedAnimationTag` replicate to clients and drive seated loop selection in the patient AnimBP/AnimInstance.
- Waiting-room, exam-waiting, treatment-waiting, and toilet seated contexts produce distinct tags (even if some map to the same animation asset initially).
- Patients are not marked seated when a seat is only reserved.
- Waiting seats become `Occupied` when the patient actually reaches the seat arrival snap.
- Patient seated state is cleared when leaving waiting seats and toilets, and locomotion visuals resume.
- Missing map entries fall back to `DefaultSeatedAnimation` without errors/broken visuals.
- Existing queueing/routing flow still functions (reservation, calling patient, toilet trip return to waiting seat).

## Assumptions
- [x] `AEMRPatient` can be extended with replicated `bIsSeated` / `SeatedAnimationTag` and patient AnimInstance seated-loop fields without compile issues (validated by Round 1 compile spike).
- [x] `UEMRPatientAnimInstance` can mirror the player seated-loop selection pattern (`TMap<FGameplayTag, UAnimSequenceBase*>` + default fallback) without compile issues (validated by Round 1 compile spike).
- [x] `UEMRToiletSubsystem::NotifySlotArrival(...)` is the authoritative toilet-arrival hook on the server (code-verified).
- [x] Cross-file hook integration is compile-feasible for the proposed design (`EMRTags`, `AEMRPatient`, `EMRBTTask_SnapToTarget`, waiting managers, `UEMRToiletSubsystem`) based on Round 2 compile spike.
- [ ] `UEMRBTTask_SnapToTarget` is the final successful-arrival code path for all waiting seat contexts in runtime behavior trees (not runtime-validated in architect phase).
- [ ] Waiting seat snap target transforms are authored such that seated loop visuals look correct at the snapped position/rotation (editor/runtime data assumption).
- [ ] All seated-patient departures from waiting seats flow through manager release paths (or equivalent paths that will be covered during implementation audit).

## Rejected Approaches

### Approach: Set patient seated state in `UEMRGameplayAbility_MoveToWaitingSeat` when seat is reserved
**Tried**: Considered toggling `bIsSeated` and setting `SeatedAnimationTag` in the MoveToSeat ability as soon as a waiting seat is assigned.
**Failed because**: This marks the patient seated before actual arrival, violating the requirement and desynchronizing visuals with movement.
**Lesson**: Reservation and occupancy are separate states; seated visuals must follow arrival/occupancy, not reservation.

### Approach: Montage-only patient seating (no AnimBP seated state)
**Tried**: Considered using only sit/stand montages on patient mesh for waiting/toilet contexts.
**Failed because**: Patients need persistent looped seated behavior across multiple contexts, and montage-only logic scales poorly for idles/replication consistency.
**Lesson**: Use replicated seated state + tag-driven AnimBP loop selection; keep montages optional for transitions only.

### Approach: Add Blackboard gameplay-tag keys for seat context and propagate through AI controller
**Tried**: Considered storing navigation/seat context tags in Blackboard so `EMRBTTask_SnapToTarget` could read exact context without manager lookup.
**Failed because**: It likely requires Blackboard asset edits and extra AI data plumbing for a feature that can be resolved from current manager assignments at arrival time.
**Lesson**: Prefer code-only arrival context resolution in current scope; revisit Blackboard context if runtime diagnostics show ambiguity.

### Approach: Set toilet seated state from `UEMRBTTask_SnapToTarget` instead of toilet subsystem arrival callback
**Tried**: Considered handling toilet seating in the generic snap task the same way as waiting seats.
**Failed because**: Toilet \"arrival\" is authoritatively defined by the toilet slot overlap/usage trigger (`NotifySlotArrival`), which can occur after generic movement snap completes.
**Lesson**: Keep toilet seated-state start tied to `UEMRToiletSubsystem::NotifySlotArrival(...)` and use the snap task only for waiting-seat arrivals.

### Approach: Manual per-seat context tag authoring on every waiting seat actor as the primary source
**Tried**: Considered adding an editor-authored seat animation tag property directly on `UEMRWaitingSeatComponent` and assigning every seat instance manually.
**Failed because**: It increases editor setup/maintenance and makes context correctness depend on per-instance authoring for a context that already exists in manager routing.
**Lesson**: Derive context from authoritative waiting managers first; reserve per-seat overrides for a follow-up only if needed.

## Prototype Validation

### Round 1
**Tested**: Compile-only prototype adding patient replicated seated state/tag to `AEMRPatient` and extending `UEMRPatientAnimInstance` with player-style tag->loop seated selection and default fallback.
**Worked**: File-scoped Rider build succeeded for `EMRPatient.h/.cpp` and `EMRPatientAnimInstance.h/.cpp` with the temporary seated-state API and AnimInstance fields.
**Failed**: No runtime/PIE validation in architect phase; no arrival-hook integration tested yet in this round.
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Locked the core patient replication + AnimInstance pattern and added explicit default seated-loop fallback requirement to Technical Specs/Acceptance Criteria.

### Round 2
**Tested**: Compile-only prototype wiring the proposed arrival/clear hooks across `EMRTags`, `AEMRPatient`, `UEMRBTTask_SnapToTarget`, waiting managers (`WaitingRoom`, `ExamWaiting`, `TreatmentWaiting`), and `UEMRToiletSubsystem`.
**Worked**: File-scoped Rider build succeeded with temporary tag declarations, patient seated-state API, waiting-seat arrival hook in snap task (including manager-based context resolution), manager release clears, and toilet start/arrival/finish seated-state transitions.
**Failed**: Runtime validation still not performed (no PIE/network session verification of actual seat occupancy timing or animation visuals).
**Wrong Assumptions**: None invalidated in compile-only validation.
**Spec Changes**: Refined stale-arrival handling to explicitly skip occupancy/seated mutation when seat assignment validation fails, and documented toilet seating as subsystem-arrival-driven rather than snap-task-driven.

## Changelog
- **v0.1 (Architect Round 1)**: Added technical specs, assumptions, rejected approaches, and Round 1 prototype validation for patient replicated seated-state + AnimInstance loop selection pattern.
- **v0.1-note**: `specs/README.md` is missing in repository; used existing spec structure conventions from other specs.
- **v0.2 (Architect Round 2)**: Compile-validated cross-file arrival/clear hook integration path, added explicit stale-arrival handling, and documented toilet-arrival hook rationale.
