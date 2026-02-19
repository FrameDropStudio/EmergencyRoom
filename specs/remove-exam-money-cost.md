# Feature: Remove Exam Money Cost

## Status: APPROVED

## Requirements

### Problem
Completing patient exams currently reduces the team's `TotalRevenue`, which makes routine diagnosis steps feel like a penalty. You want exam progression to be neutral in cost so teams are not charged for doing required exams.

### What the Player Can Do
- The player can complete any patient exam without losing team revenue.
- When an exam succeeds, patient flow still progresses exactly as before (queue updates, completion tags, treatment transition, etc.).
- Lab analyzer exam completion also does not reduce team revenue.

### Acceptance Criteria
- Completing a non-lab exam does not decrease `TotalRevenue`.
- Completing a lab analyzer exam/test sequence does not decrease `TotalRevenue`.
- Existing exam completion behavior remains intact (patients still complete exams and continue through care flow).
- Revenue can still change from other systems that are intentionally cost-bearing (for example, item purchases), unchanged by this feature.

### Out of Scope
- Rebalancing rewards, quotas, or run progression economy design.
- Changing how exam requirements are determined.
- Modifying non-exam spending systems.

### Open Questions (if any)
- None currently.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Applies exam cost in `CompleteExamForPatient` and implements `ApplyExamCostForPatient`.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - Declares exam-cost API used by other systems.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Explicitly applies lab analyzer exam cost during spin completion flow.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Defines `ExamMoneyCosts` tuning map and `GetExamMoneyCost`.
- `Source/LOD/Public/Data/EMREconomySystemGenerics.h` - Provides `SpendMoneyEffect` used by exam-cost spending application.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - Example of a separate non-exam spending flow that must remain unchanged.

### Existing Patterns
- Team economy changes are applied through Team ASC gameplay effects using `EMRTags::SetByCaller::SpendMoney` with negative magnitude for spending.
- Exam completion is centrally orchestrated in `UEMRExamQueueSubsystem`, with a special-case path for lab analyzer machine completion.
- Item spending uses its own dispenser-owned spend path and is not coupled to exam queue completion.

### Terminology
- `TotalRevenue`: replicated team revenue attribute.
- `DifficultyTuning`: tuning data asset containing exam money cost values.
- `ExamTag`: gameplay tag representing exam type (`EMR.Abilities.Exam.*`).
- `LabAnalyzer::Root`: root exam tag used for lab analyzer billing and completion flows.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h`
  - Remove the public `ApplyExamCostForPatient` API declaration.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp`
  - Remove non-lab exam billing call from `CompleteExamForPatient`.
  - Remove `ApplyExamCostForPatient` implementation and now-unused billing-only includes.
  - Keep all patient exam completion/queue/treatment transitions unchanged.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp`
  - Remove explicit lab analyzer root billing call in `HandleSpinCompleted`.
  - Keep per-test completion loop intact (`CompleteExamForPatient(Patient, TestTag, true)`).

### Data Structures
```cpp
// Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h
// Removed API (no replacement needed):
// bool ApplyExamCostForPatient(AEMRPatient* Patient, const FGameplayTag& ExamTag);

UFUNCTION(BlueprintCallable, Category = "EMR|Exam")
void CompleteExamForPatient(AEMRPatient* Patient, FGameplayTag ExamType, bool bSuccess);
```

```cpp
// Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp
void UEMRExamQueueSubsystem::CompleteExamForPatient(AEMRPatient* Patient, FGameplayTag ExamType, bool bSuccess)
{
    // Keep existing validation, queue handling, completed-tag application,
    // treatment/reception transitions, and broadcasts.
    // Remove billing side-effect for successful exams.
}
```

```cpp
// Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp
void AEMRLabAnalyzerMachine::HandleSpinCompleted()
{
    // Keep tube test completion behavior and per-test exam completion calls.
    // Remove QueueSubsystem->ApplyExamCostForPatient(...) call.
}
```

### Implementation Steps
1. Remove `ApplyExamCostForPatient` declaration from `UEMRExamQueueSubsystem` header.
2. In `UEMRExamQueueSubsystem::CompleteExamForPatient`, remove successful non-lab billing call.
3. Delete `UEMRExamQueueSubsystem::ApplyExamCostForPatient` function implementation from `.cpp`.
4. Remove now-unused includes in `EMRExamQueueSubsystem.cpp` (`EMREconomySystemGenerics`, `EMRTeamAttributeSet`, `EMRDifficultyTuningData`) if no longer referenced.
5. In `AEMRLabAnalyzerMachine::HandleSpinCompleted`, remove the lab analyzer root billing call.
6. Confirm no remaining call sites to `ApplyExamCostForPatient`.
7. Build touched files to verify compile integrity.

### WorldEvents
- No new WorldEvent contract is introduced.
- Existing exam completion signaling remains unchanged:
  - Publisher: `UEMRExamQueueSubsystem`
  - Signal: `OnExamCompleted.Broadcast(ExamType)`
  - Authority: server-owned exam subsystem flow.
- State mutation removed:
  - Removed Team ASC money-spend gameplay effect application (`SetByCaller::SpendMoney`) from exam flows.

### Critical Constraints
- Keep all gameplay-authoritative exam progression on server exactly as current architecture.
- Do not alter exam queue behavior, exam completion tags, or exam-to-treatment transitions.
- Do not modify non-exam economy spending paths (for example, item dispenser spend flow).
- Exam success/failure logic must remain functionally identical except for revenue spending removal.

### Edge Cases
- Lab analyzer still completes all required test tags; only cost side-effect is removed.
- Exams with zero or missing configured cost are unaffected (billing path removed entirely).
- `bSuccess == false` behavior remains unchanged (no additional side effects introduced).
- Legacy `DifficultyTuning` assets may still contain `ExamMoneyCosts`; those values become unused by runtime exam completion.

### Acceptance Criteria
- Completing any successful exam no longer decreases team `TotalRevenue`.
- Lab analyzer spin completion no longer triggers any team revenue spend.
- Patient exam progression and transitions remain unchanged.
- Item purchase spending and other non-exam spend systems remain unchanged.
- Touched files compile successfully.

## Assumptions
- [x] Only two runtime exam billing call sites exist (`CompleteExamForPatient` non-lab path and lab analyzer spin path), validated via repository search.
- [x] Removing exam billing API/calls is compile-safe for touched files, validated via Rider `build_project`.
- [x] Non-exam spending is independent (`EMRItemDispenser` spend path), so this feature can stay scoped.
- [ ] Removing `ExamMoneyCosts` fields from `UEMRDifficultyTuningData` may require data-asset migration handling; this is intentionally not part of this scoped change.

## Rejected Approaches

### Approach: Keep code, zero all costs in tuning data asset
**Tried**: Considered solving by setting all `ExamMoneyCosts` values to `0` in data.
**Failed because**: It keeps billing code active and relies on content discipline instead of removing exam-spend behavior at source.
**Lesson**: Remove runtime spend calls for deterministic feature behavior.

### Approach: Remove `ExamMoneyCosts` from `UEMRDifficultyTuningData` in this feature
**Tried**: Considered deleting the tuning map and getter in the same feature pass.
**Failed because**: This expands scope into data-asset/schema migration with avoidable risk for a behavior-only request.
**Lesson**: Keep this feature focused on runtime billing removal; handle data-schema cleanup as a separate task if desired.

## Prototype Validation

### Round 1
**Tested**: Temporarily removed only the `CompleteExamForPatient` non-lab billing call.
**Worked**: Non-lab exam billing path was isolated cleanly in that method.
**Failed**: Lab analyzer still billed revenue through a separate direct call in `AEMRLabAnalyzerMachine::HandleSpinCompleted`.
**Wrong Assumptions**: Initial assumption that one billing call site handled all exams was incorrect.
**Spec Changes**: Expanded affected scope to include lab analyzer machine path and subsystem API removal.

### Round 2
**Tested**: Temporarily removed both billing call sites and removed `ApplyExamCostForPatient` declaration/definition; validated touched files.
**Worked**: Rider inspections reported no file problems; Rider `build_project` on touched files returned success.
**Failed**: No runtime PIE verification executed in this architect phase.
**Wrong Assumptions**: None newly identified.
**Spec Changes**: Finalized minimal-surface implementation to three C++ files without touching tuning data schema.

## Changelog
- `v0.1` (Architect Round 1)
  - Added initial Technical Specs and identified split billing paths.
  - Documented first prototype findings and corrected scope.
- `v0.2` (Architect Round 2)
  - Validated compile-safe minimal implementation (remove billing API and both call sites).
  - Finalized assumptions, rejected approaches, and acceptance criteria.
