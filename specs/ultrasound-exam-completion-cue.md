# Feature: ultrasound-exam-completion-cue

## Status: APPROVED

## Requirements

### Problem
When the ultrasound exam is completed, the patient and player are freed immediately. You want a completion Gameplay Cue to play first, and only after it finishes should the exam actually end and free the patient and player.

### What the Player Can Do
- Complete the ultrasound exam and see a completion Gameplay Cue that is visible to all players.
- Remain in the exam until the completion cue finishes.
- Cancel during the cue to end the cue immediately, then continue patient flow and regain normal gameplay.
- After the cue ends, the patient is released and the player is freed from the exam.

### Acceptance Criteria
- A replicated completion Gameplay Cue plays when the exam is solved (visible to all players).
- The exam does not fully finish (free patient/operator) until the completion cue ends.
- If the operator cancels during the cue, the cue ends immediately and the exam finishes (patient flow continues, player freed).
- Existing exam flow (probe lock, sliders, completion) still works.

### Out of Scope
- New UI or new slider mechanics.
- Changing input mappings or exam controls.
- Reworking the GAS exam ability logic beyond completion timing.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp - TryCompleteExam() currently releases patient/operator immediately on success.
- Source/LOD/Public/Interaction/EMRUltrasoundMachine.h - has TargetFoundCueTag; likely place to add a completion cue tag.
- Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformUltrasound.cpp - exam completion ability flow.
- Source/LOD/Private/Interaction/EMRXRayMachine.cpp - shows cue timing + delayed completion pattern.
- Config/DefaultGameplayTags.ini - contains existing GameplayCue tags.

### Existing Patterns
- Ultrasound uses TargetFoundCueTag and ASC->ExecuteGameplayCue when the probe locks to a target.
- Exam completion currently happens entirely inside AEMRUltrasoundMachine::TryCompleteExam().
- XRay delays completion until cue timing is resolved.

### Terminology
- "Completion cue" = Gameplay Cue that plays when the exam is solved.
- "Free patient/operator" = detach patient and stop exam (unlock player).

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - add completion cue tag/duration/state and helper accessors.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - start/finish completion cue, delay exam completion, handle cancel during cue.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add server RPC to finish completion cue when canceling.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - route cancel to completion finish when cue active.
- `Config/DefaultGameplayTags.ini` - add `GameplayCue.Ultrasound.ExamCompleted`.
- `Content/EmergencyRoom/GAS/GameplayCues/Ultrasound/GC_Ultrasound_ExamCompleted.uasset` - new gameplay cue asset for replicated completion visuals.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRUltrasoundMachine.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Cue", meta = (Categories = "GameplayCue"))
FGameplayTag CompletionCueTag;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Cue", meta = (ClampMin = "0.0"))
float CompletionCueDuration = 1.5f;

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|Cue")
bool IsCompletionCueActive() const { return bCompletionCueActive; }

bool bCompletionCueActive = false;
TWeakObjectPtr<AEMRPlayerCharacter> CompletionCueOperator;
FTimerHandle CompletionCueTimer;

bool BeginCompletionCue(AEMRPlayerCharacter* Operator);
void HandleCompletionCueFinished(AEMRPlayerCharacter* Operator, bool bCanceled);
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(Server, Reliable)
void Server_NotifyUltrasoundCompletionCueFinished(AEMRUltrasoundMachine* Machine, bool bCanceled);
```

### Implementation Steps
1. Add `CompletionCueTag`, `CompletionCueDuration`, `bCompletionCueActive`, `CompletionCueOperator`, and `CompletionCueTimer` to `AEMRUltrasoundMachine`.
2. In `TryCompleteExam`, early return if `bCompletionCueActive` is true to avoid re-triggering completion while the cue plays.
3. After successful gameplay event dispatch:
   - If `CompletionCueTag` is valid and `CurrentOperator` exists, call `BeginCompletionCue(CurrentOperator)` and return.
   - Otherwise, complete the exam immediately (existing path).
4. Implement `BeginCompletionCue`:
   - Guard against re-entry (`bCompletionCueActive`).
   - Validate patient ASC and add the gameplay cue via `ASC->AddGameplayCue(CompletionCueTag, Params)` so it replicates to all players.
   - Set `bCompletionCueActive` and `CompletionCueOperator`.
   - Start `CompletionCueTimer` for `CompletionCueDuration` on the server.
5. Implement `HandleCompletionCueFinished` (server-only):
   - Validate `bCompletionCueActive` and operator match.
   - Clear `CompletionCueTimer`.
   - Remove the gameplay cue from the patient ASC (`RemoveGameplayCue`) so it ends for all players.
   - Clear completion cue state.
   - Detach patient + release patient.
   - Stop exam (unlock operator).
6. Player cancel handling:
   - In `TryHandleUltrasoundCancelInput`, if the ultrasound machine reports completion cue active for this operator, call `Server_NotifyUltrasoundCompletionCueFinished(Machine, true)` and return (skip normal cancel).
7. Add `Server_NotifyUltrasoundCompletionCueFinished` to call `Machine->HandleCompletionCueFinished(this, bCanceled)`.
8. Add gameplay tag `GameplayCue.Ultrasound.ExamCompleted` in `Config/DefaultGameplayTags.ini` and create the GC asset `GC_Ultrasound_ExamCompleted` (replicated cue) for visuals.

### WorldEvents
- No new gameplay events; completion still triggers `EMRTags::Abilities::Exam::Ultrasound` once, then waits on completion cue before releasing patient/operator.

### Critical Constraints
- Completion cue is replicated and visible to all players.
- Exam completion must wait until cue ends (or is canceled) before releasing patient/operator.
- Cancel during cue must end cue immediately and finish the exam (not a normal cancel/exit).

### Edge Cases
- If `CompletionCueTag` is invalid or `CurrentOperator` is null, fall back to immediate completion.
- If the cue ends and the machine/patient/operator have changed, ignore the completion callback.
- Ensure server only honors completion callbacks from the current operator.
- If `CompletionCueDuration` is zero, the cue should notify immediately.
- Guard against repeated completion attempts while `bCompletionCueActive` is true.
- If patient ASC is missing, fall back to immediate completion.

### Acceptance Criteria
- Completion cue plays for all players.
- Exam completion (release patient/operator) happens only after cue end.
- Cancel during cue ends the cue and then completes the exam.
- Existing probe/slider logic remains unchanged.

---
## Assumptions
- [ ] Patient ASC is valid when completion cue starts.
- [ ] `GameplayCue.Ultrasound.ExamCompleted` is registered in `DefaultGameplayTags.ini`.
- [ ] The cue asset is set up for replicated playback.

---
## Rejected Approaches

### Approach: Delay completion with a fixed server timer
**Tried**: Considered using a server timer to delay completion.  
**Failed because**: It does not wait for the actual cue to finish and cannot be canceled by the operator.  
**Lesson**: The cue should drive completion timing, even if the server owns the duration.

### Approach: Local-only cues
**Tried**: Considered `InvokeGameplayCueEvent` on the owning client for local-only playback.  
**Failed because**: The cue must be visible to all players.  
**Lesson**: Use server `AddGameplayCue`/`RemoveGameplayCue` for replication.

---
## Prototype Validation

### Round 1
**Tested**: Added temporary completion-cue state and server finish path in ultrasound machine.  
**Worked**: The flow is feasible: server can start a replicated cue and wait before completing.  
**Failed**: No runtime validation.  
**Wrong Assumptions**: None found yet.  
**Spec Changes**: None.

### Round 2
**Tested**: Verified the need for a `bCompletionCueActive` guard to avoid repeated `TryCompleteExam` dispatches while the cue plays.  
**Worked**: Confirms the guard should be applied before dispatch to prevent repeated gameplay events.  
**Failed**: No runtime validation.  
**Wrong Assumptions**: None found yet.  
**Spec Changes**: Added the early return when `bCompletionCueActive` is true.

---
## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation (Round 1)

### v2
- Added completion-cue guard to prevent repeated completion dispatch during cue

### v3
- Updated design to replicated cue playback (server Add/Remove)

---
## Blocker
None.





