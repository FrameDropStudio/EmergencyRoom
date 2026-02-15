# Feature: Change LabAnalyzer

## Status: APPROVED

## Requirements

### Problem
The Lab Analyzer currently makes the player manage per-test selection (colored tube decals + individual test buttons), which adds unnecessary steps for a machine flow that should be a single processing action.

### What the Player Can Do
- When a patient is assigned to the Lab Analyzer, a patient tube is created as usual.
- The player can take the patient tube and place it in the Lab Analyzer.
- The player must still respect machine operating conditions before starting:
  - The centrifuge must be balanced.
  - The lid must be closed.
- The player starts processing by pressing only the Start button.
- After processing finishes, the patient is considered completed for the Lab Analyzer immediately (no extra test-selection gating).
- The player can then remove the processed tube and throw it away in the Lab Analyzer trash.

### Acceptance Criteria
- No per-test interaction is required on the Lab Analyzer machine.
- No colored test decals are shown/used on Lab Analyzer tubes.
- No test-button selection is required or possible for the Lab Analyzer flow.
- Start still fails when machine rules are not met (for example unbalanced or lid open).
- A successful spin completion immediately advances the patient’s Lab Analyzer completion state.
- Processed patient tubes remain trashable after completion.
- Existing Lab Analyzer core loop remains intact: spawn tube -> insert tube -> close lid -> start -> complete -> remove/trash.

### Out of Scope
- Redesigning the broader patient exam/treatment system outside Lab Analyzer behavior.
- Changing non-LabAnalyzer machine interactions.
- Adding new UX/tutorial content beyond removing the old per-test flow.

### Open Questions (if any)
- None currently.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Main Lab Analyzer flow: spawn tube, lid/start handling, balancing checks, spin completion, and patient exam completion trigger.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Declares test-button structures/state (`TestButtons`, `SelectedTests`) and machine interaction API.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Tube state model for required/completed tests and test decal rendering/update logic.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - Tube replicated test fields and decal-related configuration APIs.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm-input tracing routes clicks to lid, start, and test buttons.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - `CompleteExamForPatient` and missing-required-exam logic that currently gates completion on exam tags.
- `Source/LOD/Public/GAS/EMRTags.h` - LabAnalyzer root and child test gameplay tags, plus completion tags.
- `Source/LOD/Public/Data/EMRLabAnalyzerTestData.h` - Data model used for per-test tube decal metadata.
- `Source/LOD/Private/Tests/EMRPatientFlowAllActionsTests.cpp` - Automation coverage for LabAnalyzer root queue/completion mapping assumptions.

### Existing Patterns
- Machine authority is server-side (`HasAuthority()` checks), with replicated state and client feedback via cues.
- Player confirm input does world traces and dispatches explicit server RPCs (start/lid/test).
- Tube interactions are lock-gated by machine state (`lid closed`, `spinning`, `operator present`).
- Patient progression is driven through `UEMRExamQueueSubsystem::CompleteExamForPatient(...)` using gameplay tags.
- LabAnalyzer currently treats child exam tags under `EMR.Abilities.Exam.LabAnalyzer.*` as detailed test steps.

### Terminology
- `Patient tube`: tube tied to a patient’s pending lab exam.
- `Balance tube`: non-patient tube used to satisfy centrifuge balance.
- `Operator`: seated player currently controlling a Lab Analyzer machine.
- `Selected tests`: machine-side chosen child lab tags for the current run.
- `Required/Completed tests`: tube-side tags used to determine whether exam completion can trigger.
- `LabAnalyzer root exam`: `EMR.Abilities.Exam.LabAnalyzer` (non-child umbrella exam).

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h`
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp`
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h`
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
// Remove obsolete server RPC for per-test LabAnalyzer button presses.
UFUNCTION(Server, Reliable)
void Server_HandleLabAnalyzerStartPressed(AEMRLabAnalyzerMachine* Machine);

UFUNCTION(Server, Reliable)
void Server_HandleLabAnalyzerLidPressed(AEMRLabAnalyzerMachine* Machine);

// REMOVED
// UFUNCTION(Server, Reliable)
// void Server_HandleLabAnalyzerTestButtonPressed(AEMRLabAnalyzerMachine* Machine, FGameplayTag TestTag);
```

```cpp
// Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h
void HandleStartButtonPressed(AEMRPlayerCharacter* Player);
void HandleLidTogglePressed(AEMRPlayerCharacter* Player);

// REMOVED (test selection flow)
// void HandleTestButtonPressed(AEMRPlayerCharacter* Player, const FGameplayTag& TestTag);
// bool GetTestTagForComponent(const UPrimitiveComponent* Component, FGameplayTag& OutTag) const;
```

```cpp
// Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp
void AEMRLabAnalyzerMachine::HandleSpinCompleted()
{
    ...
    for (AEMRLabAnalyzerTube* Tube : InsertedTubes)
    {
        if (!Tube || Tube->IsBalanceTube())
        {
            continue;
        }

        FGameplayTagContainer CompletionExamTags = Tube->GetRequiredTests();
        if (CompletionExamTags.IsEmpty())
        {
            CompletionExamTags.AddTag(EMRTags::Abilities::Exam::LabAnalyzer::Root);
        }

        Tube->MarkTestsCompleted(CompletionExamTags);

        if (!QueueSubsystem || Tube->HasTriggeredExamCompletion() || Tube->IsAbandoned())
        {
            continue;
        }

        AEMRPatient* Patient = Tube->GetOwningPatient();
        if (!Patient)
        {
            continue;
        }

        for (const FGameplayTag& ExamTag : CompletionExamTags)
        {
            if (ExamTag.IsValid())
            {
                QueueSubsystem->CompleteExamForPatient(Patient, ExamTag, true);
            }
        }

        Tube->MarkExamCompletionTriggered();
    }
    ...
}
```

```cpp
// Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp
FGameplayTagContainer AEMRLabAnalyzerMachine::GetLabTestsForPatient(AEMRPatient* Patient, const FGameplayTag& ExamTag) const
{
    FGameplayTagContainer Result;
    ...
    // Pull all currently-missing LabAnalyzer exams (root + children) for this patient.
    const FGameplayTagContainer MissingTests = QueueSubsystem->GetMissingRequiredExamsForPatient(Patient);
    for (const FGameplayTag& MissingTag : MissingTests)
    {
        if (MissingTag.MatchesTag(EMRTags::Abilities::Exam::LabAnalyzer::Root))
        {
            Result.AddTag(MissingTag);
        }
    }

    // Fallback with no machine test-buttons dependency.
    if (Result.IsEmpty() && ExamTag.MatchesTag(EMRTags::Abilities::Exam::LabAnalyzer::Root))
    {
        Result.AddTag(
            ExamTag.MatchesTagExact(EMRTags::Abilities::Exam::LabAnalyzer::Root)
                ? EMRTags::Abilities::Exam::LabAnalyzer::Root
                : ExamTag);
    }

    return Result;
}
```

```cpp
// Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp
// Keep RequiredTests/CompletedTests for gameplay, but disable visual test decals.
void AEMRLabAnalyzerTube::GetTestDecalComponents(TArray<UDecalComponent*>& OutDecals) const
{
    OutDecals.Reset();
}

void AEMRLabAnalyzerTube::UpdateDecalMarkersForComponents(
    const TArray<UDecalComponent*>& Decals,
    TArray<TObjectPtr<UMaterialInstanceDynamic>>& InOutMIDs)
{
    (void)InOutMIDs;
    for (UDecalComponent* Decal : Decals)
    {
        if (Decal)
        {
            Decal->SetVisibility(false, true);
            Decal->SetHiddenInGame(true, true);
        }
    }
}
```

### Implementation Steps
1. Remove per-test interaction API surface:
   - Delete `Server_HandleLabAnalyzerTestButtonPressed` declaration/implementation from `AEMRPlayerCharacter`.
   - Delete test-button selection handling from `TryHandleLabAnalyzerButtonSelect` so confirm only targets lid and start.
   - Delete `HandleTestButtonPressed` and `GetTestTagForComponent` from `AEMRLabAnalyzerMachine`.
2. Preserve machine operation gates exactly as-is:
   - `Start` still requires server authority, active operator, lid closed, balanced rotor, and at least one patient tube.
   - Rejected starts still play existing rejection cues.
3. Change tube completion to one-pass lab processing on spin completion:
   - On spin end, for each non-balance, non-abandoned tube, compute `CompletionExamTags` from tube `RequiredTests`.
   - If empty, fallback to `EMRTags::Abilities::Exam::LabAnalyzer::Root`.
   - Mark those tags completed on the tube and immediately call `CompleteExamForPatient(...)` for each tag.
   - Mark tube completion-triggered once to prevent duplicate dispatch.
4. Remove dependency on machine test-button config for patient-tube initialization:
   - Update `GetLabTestsForPatient` fallback to use queued exam tag/root directly.
   - Remove `AddFallbackLabTest(...)` helper and all fallback logic based on `TestButtons`.
5. Disable colored tube decal visuals while keeping gameplay data:
   - Make tube decal query/update paths return no visual decals and force hidden state.
   - Ensure first-person carried tube preview also receives no decals via existing `GetTestDecalComponents` call path.
6. Keep server authority and replication model unchanged:
   - No client-side authoritative exam completion.
   - No direct UI mutation of gameplay state.
7. Validate with full build after implementation and manually verify in PIE (host + client) for the single-pass LabAnalyzer loop.

### WorldEvents
- Existing LabAnalyzer entry event remains unchanged:
  - Publisher: `AEMRLabAnalyzerMachine::GetInteractionEventData_Implementation`
  - Tag: `EMRTags::Machine::LabAnalyzer`
  - Authority: server gameplay ability path.
- Existing tube use event remains unchanged:
  - Publisher: `UEMRCarryableComponent` on tube use/place
  - Tag: `EMRTags::Event::LabAnalyzer::UseTube`
  - Consumer: `UEMRGameplayAbility_UseLabAnalyzerTube` on server.
- Completion mutation stays server-authoritative through queue subsystem:
  - Publisher: `AEMRLabAnalyzerMachine::HandleSpinCompleted`
  - Call: `UEMRExamQueueSubsystem::CompleteExamForPatient(Patient, ExamTag, true)`
  - Result: queue mutation + patient completion tags + routing transition.
- No new gameplay event channels are introduced.

### Critical Constraints
- All exam completion dispatches must remain server-side (`HasAuthority()` path only).
- Start gating behavior (balanced + lid closed + operator ownership) must remain unchanged.
- A single successful spin must complete all LabAnalyzer-required exam tags for the processed patient tube in that pass.
- Per-test button interaction must be impossible from player input.
- Tube decal visuals for LabAnalyzer tests must not render in world or first-person preview.
- Any newly added editor-exposed UPROPERTY must remain under `EMR` parent category (no new ones expected for this feature).

### Edge Cases
- Tube has no `RequiredTests` (data/config anomaly): fallback completion with LabAnalyzer root tag.
- Patient missing/destroyed before spin completes: skip completion dispatch for that tube safely.
- Queue subsystem unavailable: skip completion dispatch, but do not crash or deadlock machine state.
- Tube already marked completion-triggered: do not dispatch duplicate completion events.
- Player traces non-start button mesh on machine: no-op; start/lid still usable.

### Acceptance Criteria
- Confirm input while operating LabAnalyzer only supports lid toggle and start press; test-button input path no longer exists.
- No colored blood-test decals appear on LabAnalyzer tubes (world and first-person carried preview).
- LabAnalyzer run still requires: insert tube, maintain balance, close lid, press start.
- On successful spin completion, patient LabAnalyzer exam progression happens immediately in that same run without additional per-test selection.
- Processed patient tube can be removed and trashed as before.
- Feature compiles successfully.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Removing test-button RPC/API surface (`Server_HandleLabAnalyzerTestButtonPressed`, machine test-button handlers) is compile-feasible without cascading compile errors.
- [ ] Existing `CompleteExamForPatient` queue resolution supports LabAnalyzer hierarchical matching when dispatching LabAnalyzer exam tags from a single spin pass.
- [x] First-person tube preview safely handles empty decal-component results.
- [ ] Runtime LabAnalyzer machine blueprint/level setup does not require selected-tests Blueprint event updates for any remaining UX logic.
- [ ] Existing pathology/queue data does not depend on showing per-test colors to communicate mandatory gameplay-critical state after this change.
- [ ] Host/client runtime verification confirms immediate patient progression after one spin for multi-test lab patients.

## Rejected Approaches

### Approach: Complete only `EMR.Abilities.Exam.LabAnalyzer` root once per spin
**Tried**: Considered dispatching a single root completion call only.  
**Failed because**: Queue resolution may remove only one queued lab entry when specific child lab exam tags are queued, leaving residual lab queue state.  
**Lesson**: One spin should dispatch completion for all required lab exam tags associated with the tube.

### Approach: Keep test-button traces/RPCs but ignore results server-side
**Tried**: Keep player trace path and RPC for compatibility, but no-op on machine.  
**Failed because**: Leaves dead interaction path and unnecessary network call surface for a removed feature.  
**Lesson**: Remove obsolete input/RPC surface, not just behavior.

### Approach: Remove physical test-button meshes from C++ only
**Tried**: Considered full physical removal of test-button visuals from machine actor via C++ changes alone.  
**Failed because**: Visual mesh composition can be authored in assets/blueprints and may require asset edits outside this code-only feature scope.  
**Lesson**: Remove gameplay interaction and decal/test logic in code; treat any mesh-asset cleanup as follow-up content work if needed.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype that removed player-side test button selection path and switched spin completion to one-pass completion based on required tube tags (with root fallback).  
**Worked**: Project build succeeded; changed completion path and input flow are compile-feasible.  
**Failed**: No runtime validation in PIE during architecture phase.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Locked in one-pass completion strategy and removal of per-test input dependence.

### Round 2
**Tested**: Temporary prototype that removed obsolete test-button RPC/API surfaces in `AEMRPlayerCharacter` and `AEMRLabAnalyzerMachine` declarations/definitions.  
**Worked**: Project build succeeded after API removal; no compile-time dependency blocked cleanup.  
**Failed**: No runtime validation in PIE during architecture phase.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Finalized removal of test-button RPC and machine handler/query API from implementation plan.

## Changelog
- v0.1: Added initial Technical Specs with one-pass completion model, constraints, assumptions, and Prototype Validation Round 1.
- v0.2: Refined specs to remove obsolete test-button API surface and documented Prototype Validation Round 2.
- v0.2-note: `specs/README.md` is not present in repository; format follows established spec conventions in existing spec files.
