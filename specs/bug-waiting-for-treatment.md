# Feature: Bug waiting for treatment

## Status: APPROVED

## Requirements

### Problem
The reception **No Exam** validation can currently accept patients even when the treatment area has no capacity, which is inconsistent with exam validation rules and allows manual bypass of intended flow limits.

### What the Player Can Do
- During **manual reception validation**, the player can validate **No Exam** only when treatment intake has capacity.
- If treatment intake has no available bed and no available treatment waiting seat, manual **No Exam** validation is blocked.
- In that blocked case, the player gets the same validation failure behavior used by the existing exam-capacity failure flow (same error path/feedback behavior).
- Patients transitioning from completed exams to treatment are **not** blocked by this new rule; they continue current behavior and can wait near treatment waiting seating when no slot is immediately available.

### Acceptance Criteria
- Manual reception validation with **No Exam** is rejected when treatment has neither bed capacity nor treatment waiting-seat capacity.
- Rejected manual validation does not route the patient to treatment.
- Rejected manual validation uses the same reception failure feedback path as existing capacity failure behavior.
- Manual reception validation with **No Exam** succeeds when treatment has capacity.
- Transition from exam completion to treatment remains unchanged and still supports waiting near treatment waiting seats when full.
- Exam-selection validation behavior remains unchanged.

### Out of Scope
- Changing exam-to-treatment transition behavior.
- Changing exam requirement logic or pathology logic.
- Introducing new UX copy/message types.
- Reworking treatment queue internals outside the manual reception no-exam gate.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Server-authoritative reception validation; existing exam-capacity block is here and should be mirrored for manual no-exam validation scope.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Reception validation enum/event contract consumed by UI.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Existing reception validation error handling and message display behavior.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Validation error text configuration fields.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - `BypassExamQueueToTreatment` and exam-to-treatment transition path that must remain unchanged.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - Public exam queue API.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Treatment queue intake and waiting-seat assignment/overflow behavior.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - Treatment subsystem APIs and waiting manager access.
- `Source/LOD/Public/Environment/EMRTreatmentWaitingManagerComponent.h` - Treatment waiting seat manager API for seat availability checks.
- `Source/LOD/Private/Environment/EMRTreatmentWaitingManagerComponent.cpp` - Current behavior when no treatment seat is free (queue/overflow behavior).
- `Source/LOD/Public/Environment/EMRExamWaitingManagerComponent.h` - Existing `HasFreeSeat()` pattern to mirror for treatment waiting manager.

### Existing Patterns
- Manual reception validation is enforced on server in `Server_CompleteReceptionTask`.
- Capacity failure uses reception machine failure cue + `Client_NotifyReceptionValidationResult(...)`.
- Triage widget already maps capacity failures to a waiting-seat-unavailable message.
- Exam flow already has a pre-validation capacity check; no-exam currently bypasses treatment pre-check.
- Exam->treatment transition currently tolerates no immediate slot and keeps patient flow moving toward waiting/overflow behavior.

### Terminology
- **Manual reception validation**: Player clicking Validate from reception triage UI.
- **No Exam**: Reception selection that routes patient directly toward treatment path.
- **Treatment capacity**: Combined availability of treatment beds and treatment waiting seats.
- **Exam->treatment transition**: Automatic progression after exam completion.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp`
- `Source/LOD/Public/Environment/EMRTreatmentWaitingManagerComponent.h`
- `Source/LOD/Private/Environment/EMRTreatmentWaitingManagerComponent.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Environment/EMRTreatmentWaitingManagerComponent.h
UCLASS(ClassGroup = (EMR), Blueprintable, BlueprintType, meta = (BlueprintSpawnableComponent))
class LOD_API UEMRTreatmentWaitingManagerComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category = "EMR|TreatmentWaiting")
    bool HasFreeSeat() const;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h
UCLASS()
class LOD_API UEMRTreatmentSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category = "EMR|Treatment")
    bool AreAllTreatmentWaitingSeatsFull() const;
};
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerController.cpp
void AEMRPlayerController::Server_CompleteReceptionTask_Implementation(
    AEMRPatient* Patient,
    const TArray<FGameplayTag>& Exams,
    bool bNoExamNeeded)
{
    // Existing checks...
    // New no-exam-only treatment capacity gate:
    // if no bed and no treatment waiting seat -> fail with existing reception failure path.
}
```

### Implementation Steps
1. Add treatment waiting-seat availability query.
- Add `HasFreeSeat() const` to `UEMRTreatmentWaitingManagerComponent` mirroring exam waiting manager behavior.
- Implementation scans `RegisteredSeats` and returns true on first free seat; false otherwise.

2. Add treatment waiting-capacity guard API.
- Add `AreAllTreatmentWaitingSeatsFull() const` to `UEMRTreatmentSubsystem`.
- Implementation:
  - Resolve manager through `FindTreatmentWaitingManager()`.
  - If no manager found, return `false` (match existing exam-capacity guard behavior when manager is missing).
  - Return `false` if manager has any free seat; otherwise return `true`.

3. Gate manual no-exam reception validation by treatment capacity.
- In `AEMRPlayerController::Server_CompleteReceptionTask_Implementation`, after existing exam-selection/exam-seat checks and before `BypassExamQueueToTreatment(...)`:
  - Only when `bNoExamNeeded` is true, resolve `UEMRTreatmentSubsystem`.
  - Compute full-capacity as:
    - `!TreatmentSubsystem->HasAvailableBed()`
    - `&& TreatmentSubsystem->AreAllTreatmentWaitingSeatsFull()`
  - On full-capacity:
    - Play reception failure cue (same as existing failure path).
    - Notify client with `EEMRReceptionValidationResult::NoExamWaitingSeatAvailable`.
    - Return without routing patient.

4. Keep exam->treatment transition unchanged.
- Do not modify:
  - `UEMRExamQueueSubsystem::BypassExamQueueToTreatment`
  - `UEMRExamQueueSubsystem::TransitionPatientToTreatment`
  - `UEMRTreatmentSubsystem::AddPatientToTreatmentQueue`
- This preserves overflow/waiting behavior for automatic exam completion transitions.

### WorldEvents
- No new gameplay-authoritative event bus/event tag messages are introduced.
- Existing signal flow remains:
  - Publisher: `AEMRPlayerController` reception RPC (`Server_CompleteReceptionTask`)
  - Subscriber/handler: server-side reception + queue/treatment subsystems
- Existing client feedback signal remains:
  - `Client_NotifyReceptionValidationResult(Patient, EEMRReceptionValidationResult::NoExamWaitingSeatAvailable)` for blocked validation.

### Critical Constraints
- The new capacity block applies only to manual reception validation (`Server_CompleteReceptionTask` no-exam branch).
- Automatic exam->treatment transitions must remain untouched.
- Use existing validation failure result (`NoExamWaitingSeatAvailable`) and existing reception cue flow; no new error enum values/messages.
- Keep authoritative decision on server only.
- Do not consume/modify treatment waiting seats during validation checks.

### Edge Cases
- Treatment subsystem missing: do not add new hard fail path; keep existing behavior (avoid blocking due to subsystem resolution failure).
- Treatment waiting manager missing: treat as not-full for parity with exam waiting check pattern.
- Bed available but no waiting seat: no-exam validation succeeds (bed capacity is sufficient).
- No bed but waiting seat available: no-exam validation succeeds (patient can wait).
- No bed and no waiting seat: no-exam validation fails with existing reception capacity error path.
- Concurrent seat changes between validation and queueing: existing subsystem behavior remains authoritative after acceptance.

### Acceptance Criteria
- Manual no-exam validation is rejected only when treatment has neither free bed nor free treatment waiting seat.
- Rejection path uses the same failure cue + `NoExamWaitingSeatAvailable` client result.
- Successful manual no-exam validation still routes via existing `BypassExamQueueToTreatment`.
- Exam-assignment validation behavior is unchanged.
- Exam->treatment automatic transition behavior is unchanged.

## Assumptions
- [x] `UEMRTreatmentWaitingManagerComponent` can safely expose `HasFreeSeat()` as a pure read over `RegisteredSeats` (prototype compile validated).
- [x] Reusing `EEMRReceptionValidationResult::NoExamWaitingSeatAvailable` preserves expected UI error behavior for capacity blocking (existing widget mapping confirmed).
- [x] Capacity check placement in `Server_CompleteReceptionTask` scopes the change to manual reception validation only.
- [ ] Runtime maps consistently provide treatment bed registration and treatment waiting manager setup matching current flow assumptions.
- [ ] Returning `false` when treatment waiting manager is missing is acceptable for all target maps/network sessions.

## Rejected Approaches

### Approach: Block in `UEMRExamQueueSubsystem::BypassExamQueueToTreatment`
**Tried**: Considered adding treatment-capacity rejection in bypass/transition path.  
**Failed because**: It would also affect exam->treatment automatic progression, which must remain unchanged per requirements.  
**Lesson**: The block must live in manual reception validation only.

### Approach: Probe seat availability by calling `RequestSeatForPatient` during validation
**Tried**: Considered checking treatment waiting capacity by invoking `RequestSeatForPatient` and rolling back.  
**Failed because**: `RequestSeatForPatient` mutates queue/seat state and can trigger side effects.  
**Lesson**: Capacity validation needs side-effect-free read APIs.

## Prototype Validation

### Round 1
**Tested**: Temporary compile prototype adding:
- `HasFreeSeat()` to treatment waiting manager.
- `AreAllTreatmentWaitingSeatsFull()` to treatment subsystem.
- no-exam capacity guard in `Server_CompleteReceptionTask`.
  
**Worked**:
- Prototype compiled successfully using Rider MCP targeted rebuild on touched files.
- Include dependencies and call graph were valid (`EMRPlayerController -> UEMRTreatmentSubsystem -> UEMRTreatmentWaitingManagerComponent`).
- Existing reception failure feedback path reused cleanly.
  
**Failed**:
- Runtime multiplayer validation was not executed in architect pass.
  
**Wrong Assumptions**:
- None invalidated by compile prototype.
  
**Spec Changes**:
- Locked design to a read-only capacity API path (`HasFreeSeat`, `AreAllTreatmentWaitingSeatsFull`) and manual-reception-only guard placement.

### Round 2
**Tested**: Repeated temporary compile prototype using final API names/signatures and guard placement:
- `UEMRTreatmentWaitingManagerComponent::HasFreeSeat() const`
- `UEMRTreatmentSubsystem::AreAllTreatmentWaitingSeatsFull() const`
- no-exam-only block in `AEMRPlayerController::Server_CompleteReceptionTask_Implementation`

**Worked**:
- Second targeted Rider MCP build succeeded on all touched files.
- No additional module dependencies were required beyond adding `EMRTreatmentSubsystem` include in `EMRPlayerController.cpp`.
- Spec-scoped behavior remained isolated to manual reception validation path.

**Failed**:
- Runtime PIE/network scenario validation still pending for developer implementation pass.

**Wrong Assumptions**:
- None invalidated in this round.

**Spec Changes**:
- Added explicit note in Context Notes to mirror exam waiting manager `HasFreeSeat()` implementation style for consistency.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1 from compile-validated prototype.
- `v0.3` - Completed Architect pass 2, revalidated compile feasibility with the finalized API shape, and added Prototype Validation Round 2 notes.
- `v0.4` - Marked spec READY after architecture approval gate.
- `v0.5` - Marked spec APPROVED for implementation.
