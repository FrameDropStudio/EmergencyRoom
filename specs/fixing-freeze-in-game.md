# Feature: Fixing freeze in game

## Status: APPROVED

## Requirements

### Problem
Selecting LabAnalyzer for a patient in the triage detail UI and validating causes a multi-second freeze and error logs in standalone play, disrupting the reception flow.

### What the Player Can Do
- The player can select the LabAnalyzer exam and press Validate without the game freezing.
- The player sees the reception task complete and the lab workflow begin smoothly (tube spawn/queue) with no disruptive error popups.
- If the same underlying mistake exists in other machine flows, those are fixed too without changing player-facing behavior.

### Acceptance Criteria
- No multi-second hitch/freeze occurs when validating a LabAnalyzer selection in standalone play.
- The error/ensure about binding `HandlePatientDestroyed` does not occur during this flow.
- LabAnalyzer tube creation and patient queue behavior still function as before from the player's perspective.
- Any parallel fixes to other machines do not introduce regressions in their normal use.

### Out of Scope
- Changing LabAnalyzer gameplay rules, exam selection UX, or test definitions.
- Broad performance optimizations unrelated to the freeze trigger.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Spawns tubes on patient queue and calls `InitializeTube`.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Binds to patient destroyed delegate in `BindToPatient`, where the ensure originates.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - Declares `HandlePatientDestroyed` and related binding targets.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - LabAnalyzer selection and Validate button handler flow.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` / `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Server reception task completion path (called by Validate).

### Existing Patterns
- LabAnalyzer machine listens to `UEMRExamQueueSubsystem::OnPatientQueuedForExam` and spawns a patient tube on queue.
- Tube binding uses `Patient->OnDestroyed.AddDynamic(...)` which requires a UFUNCTION target.

### Terminology
- "LabAnalyzer" = lab exam machine and associated tube workflow.
- "Validate" = completes reception task for a patient in triage UI.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - mark `HandlePatientDestroyed` as `UFUNCTION` so dynamic delegate binding is valid.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - guard binding when patient is already being destroyed to avoid binding to pending-kill objects.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h
private:
    UFUNCTION()
    void HandlePatientDestroyed(AActor* DestroyedActor);
```

### Implementation Steps
1. In `AEMRLabAnalyzerTube`, add `UFUNCTION()` to `HandlePatientDestroyed` declaration.
2. In `AEMRLabAnalyzerTube::BindToPatient`, guard before binding:
   - If `!IsValid(Patient)` return.
   - If `Patient->IsActorBeingDestroyed()` call `MarkAbandoned()` and return so the tube does not keep a dead owner.
3. Keep the rest of the tube initialization flow unchanged (tests, decals, replication).

### WorldEvents
- No new WorldEvents are introduced.
- Existing flow uses `UEMRExamQueueSubsystem::OnPatientQueuedForExam` (unchanged).

### Critical Constraints
- Do not alter LabAnalyzer gameplay rules or UI flow; only eliminate the freeze/ensure.
- All authoritative state changes remain server-side; no client-side fixes.
- Keep replication behavior for tube state unchanged.

### Edge Cases
- Patient invalid or pending kill when queued: tube does not bind; if being destroyed, tube is marked abandoned.
- Patient destroyed after binding: `HandlePatientDestroyed` marks tube abandoned as before.
- Duplicate queue events: existing spawn map still prevents duplicate tubes.

### Acceptance Criteria
- No multi-second hitch/freeze occurs when validating a LabAnalyzer selection in standalone play.
- The ensure about binding `HandlePatientDestroyed` does not appear.
- LabAnalyzer tube spawn/queue behavior is unchanged.
- No regressions in other machine flows.

---

## Assumptions
- [x] `HandlePatientDestroyed` is the dynamic delegate target for `Patient->OnDestroyed.AddDynamic(...)` and must be marked `UFUNCTION`.
- [ ] The ensure/freeze is primarily caused by the invalid dynamic delegate binding (not by a separate heavy operation during tube spawn).
- [ ] Patients can be queued while already being destroyed in rare cases, and guarding that path is safe.

---

## Rejected Approaches

### Approach: Ignore the ensure or disable stack-walk logging
**Tried**: Not implemented.
**Failed because**: It would hide the symptom without fixing the invalid delegate binding and could mask other issues.
**Lesson**: Fix the binding contract at the source.

---

## Prototype Validation

### Round 1
**Tested**: Added `UFUNCTION()` to `HandlePatientDestroyed` and guarded `BindToPatient` against `IsActorBeingDestroyed()`.
**Worked**: The code changes are valid per UE dynamic delegate requirements and address the specific ensure signature.
**Failed**: No runtime compile or in-editor test performed in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added explicit `UFUNCTION()` requirement and destroy-guard step.

### Round 2
**Tested**: Re-applied the `UFUNCTION()` change and validated a stricter `IsValid(Patient)` + `IsActorBeingDestroyed()` guard in `BindToPatient`.
**Worked**: Guard logic is consistent with UE validity checks and avoids binding to pending-kill actors.
**Failed**: No runtime compile or in-editor test performed in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Updated guard step to use `IsValid(Patient)` before destroy check.

---

## Changelog

### v0
- Initial draft.

### v1
- Added Technical Specs, assumptions, and prototype validation (round 1).

### v2
- Refined binding guard requirements and added prototype validation (round 2).

---

## Blocker
