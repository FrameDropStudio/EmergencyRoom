# Feature: refactor-reception

## Status: APPROVED

## Requirements

### Problem
At reception, players can currently confirm incorrect exam choices for a patient, which weakens the triage gameplay decision and lets wrong choices pass without consequence.

### What the Player Can Do
At the reception machine, the player selects exams for a patient and presses Validate.
- If the selected exams are exactly the exams required by that patient’s pathology (no missing, no extra), validation succeeds.
- If the selection is incorrect in any way, validation fails.
- If “No Exam” is selected, it succeeds only when that patient requires zero exams.
- On failure, the detail panel stays open and exam selections are cleared so the player can retry immediately.
- On both success and failure, nearby players receive the corresponding gameplay cue feedback.

### Acceptance Criteria
- Validation only succeeds on exact exam-set match.
- Validation fails when exams are incomplete or include extras.
- “No Exam” succeeds only when required exam count is zero.
- On success: success cue plays and patient flow continues.
- On failure: failure cue plays, selections reset, and detail panel remains open on the same patient.
- Success/failure cues are perceivable by nearby players (not only the validating player).

### Out of Scope
- Changing pathology-to-required-exam data content.
- Adding/removing exam types.
- Redesigning reception UI layout.
- Reworking non-reception machine logic.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - current Validate flow closes panel immediately; selection reset/keep-open behavior must be adjusted.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - selection state and button handlers for exam choices.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - server RPC entry point (`Server_CompleteReceptionTask`) currently routes without strict match check.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - declaration of reception completion RPC used by UI.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - authoritative required-exam derivation by pathology and patient flow transitions.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - exam requirement query surface and queue APIs.
- `Source/LOD/Public/Data/EMRExamRequirementsForPathologyMapping.h` - data model for required exams per pathology.
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp` - panel open/close interactions and close callback behavior.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - parallel triage widget flow with same panel close pattern.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` and `Source/LOD/Public/Interaction/EMRItemDispenser.h` - established success/failure gameplay cue execution pattern.

### Existing Patterns
- Client-side triage UI gathers selection, server-side controller/subsystem owns authoritative decision.
- Required exams are data-driven from pathology mappings via subsystem.
- Detail panel close currently clears patient/selection state.
- Gameplay cues are executed through ASC with configured success/failure cue tags.

### Terminology
- “Exact exams” = selected set equals required set (strict equality).
- “No Exam” = explicit no-exam choice, valid only for zero-required-exam patients.
- “Detail panel” = reception patient detail UI opened from triage list.
- “Nearby players” = players in proximity who should perceive triage result cue feedback.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h`
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h`
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp`

### Data Structures
```cpp
// EMRReceptionMachine.h
UFUNCTION(BlueprintCallable, Category = "EMR|Machine|Reception")
void PlayValidationCueForNearbyPlayers(bool bSuccess, AActor* InstigatorActor);

UPROPERTY(EditDefaultsOnly, Category = "EMR|Machine|Reception|Cue", meta = (Categories = "GameplayCue"))
FGameplayTag ValidationSuccessCueTag;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Machine|Reception|Cue", meta = (Categories = "GameplayCue"))
FGameplayTag ValidationFailureCueTag;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Machine|Reception|Cue", meta = (ClampMin = "0.0"))
float ValidationCueRadius = 2000.0f;
```

```cpp
// EMRPlayerController.h
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnReceptionValidationResult, AEMRPatient*, bool);

UFUNCTION(Client, Reliable)
void Client_NotifyReceptionValidationResult(AEMRPatient* Patient, bool bSuccess);

FOnReceptionValidationResult OnReceptionValidationResult;

bool DoesReceptionSelectionMatchRequiredExams(
    UEMRExamQueueSubsystem* ExamQueue,
    AEMRPatient* Patient,
    const TArray<FGameplayTag>& Exams,
    bool bNoExamNeeded) const;
```

```cpp
// EMRTriagePatientDetailWidget.h
void HandleReceptionValidationResult(AEMRPatient* Patient, bool bSuccess);
void BindToOwningPlayerController();
void UnbindFromOwningPlayerController();

TWeakObjectPtr<AEMRPlayerController> CachedPlayerController;
bool bWaitingValidationResult = false;
```

```cpp
// EMRPlayerController.cpp (file-local helper)
static FGameplayTag NormalizeReceptionExamTag(const FGameplayTag& ExamTag);
// Collapses EMR.Abilities.Exam.LabAnalyzer.* to EMR.Abilities.Exam.LabAnalyzer
```

### Implementation Steps
1. **Add reception cue broadcaster on machine**
   - Implement `AEMRReceptionMachine::PlayValidationCueForNearbyPlayers` (server-only).
   - Iterate nearby `AEMRPlayerCharacter` within `ValidationCueRadius` and call `ASC->ExecuteGameplayCue(...)`.
   - Initialize default cue tags from `GameplayCue.ExamSuccess` and `GameplayCue.ExamFailure` in constructor.

2. **Add authoritative strict validation in player controller**
   - In `Server_CompleteReceptionTask`, before mutating patient flow:
     - Query `ExamQueue->GetMissingRequiredExamsForPatient(Patient)`.
     - Normalize required and selected tags to reception-selectable set (collapse LabAnalyzer hierarchy to root).
     - Enforce exact set equality.
   - `bNoExamNeeded` succeeds only when normalized required set is empty.
   - On mismatch:
     - Do not call `AddPatientToExamQueue` / `BypassExamQueueToTreatment`.
     - Do not clear occupied patient.
     - Trigger reception failure cue via reception machine.
     - Send `Client_NotifyReceptionValidationResult(Patient, false)`.
   - On success:
     - Keep existing flow (`BypassExamQueueToTreatment` or `AddPatientToExamQueue`).
     - Clear occupied patient from reception machine.
     - Trigger success cue via reception machine.
     - Send `Client_NotifyReceptionValidationResult(Patient, true)`.

3. **Add client result bridge for UI**
   - Implement `Client_NotifyReceptionValidationResult_Implementation` to broadcast `OnReceptionValidationResult` on owning controller.

4. **Update triage detail widget behavior**
   - Bind/unbind to owning `AEMRPlayerController::OnReceptionValidationResult` during construct/destruct.
   - On Validate click:
     - Send existing server RPC.
     - Set `bWaitingValidationResult = true` and disable Validate button while pending.
     - Do not close panel immediately.
   - On validation result callback for active patient:
     - Success: close detail panel (`OnCloseRequested.Broadcast()`).
     - Failure: keep panel open, clear exam selection (`ResetExamSelection()`), and re-enable input.

### WorldEvents
- **Client/UI**: Player clicks Validate in `UEMRTriagePatientDetailWidget`.
- **Server RPC**: `AEMRPlayerController::Server_CompleteReceptionTask` receives selected exams.
- **Server decision**: strict exact-match validation against required remaining exams.
- **Server state mutation (success only)**: patient enters exam queue or bypasses to treatment; reception occupancy cleared.
- **Server cue fan-out**: reception machine executes success/failure gameplay cue for nearby players via each nearby player ASC.
- **Client feedback**: owning controller receives `Client_NotifyReceptionValidationResult`, widget updates panel/selection state.

### Critical Constraints
- Validation decision is server-authoritative; UI must not decide acceptance.
- UI must not close panel on failed validation.
- Failure path must not mutate patient flow or clear reception occupancy.
- Exact-match comparison must normalize LabAnalyzer sub-tags to root (UI only exposes one LabAnalyzer button).
- Editor-exposed UPROPERTY additions must stay under `EMR` parent categories.

### Edge Cases
- Duplicate selected tags should not cause false mismatch (set comparison).
- Selected `EMR.Abilities.Exam.None` with any required exam present must fail.
- Required exams containing `EMR.Abilities.Exam.LabAnalyzer.*` should be satisfiable by selecting LabAnalyzer root.
- If result callback arrives for a non-active patient panel, widget ignores it.
- If no reception machine is resolved on server, skip cue playback but still return validation result to UI.

### Acceptance Criteria
- Validate only succeeds on exact normalized set equality.
- No-exam succeeds only when no required exams remain.
- Failed validation plays failure cue to nearby players and keeps detail panel open with cleared buttons.
- Successful validation plays success cue to nearby players and continues existing patient flow.
- Works for both triage entry points using `UEMRTriagePatientDetailWidget`.

---

## Assumptions
- [x] `UEMRExamQueueSubsystem::GetMissingRequiredExamsForPatient` is available server-side from player controller and can be used as the strict-validation baseline.
- [x] `Client` RPC + controller multicast delegate can safely drive reception widget result handling.
- [x] Nearby-player cue fan-out via iterating `AEMRPlayerCharacter` and calling `ASC->ExecuteGameplayCue` compiles and matches existing project patterns.
- [ ] Using "missing required exams" (remaining exams) is the intended interpretation for "required exams" after prior completed exams.
- [ ] `GameplayCue.ExamSuccess` and `GameplayCue.ExamFailure` assets are present and correctly configured for multiplayer hearing/visibility in all maps.

---

## Rejected Approaches

### Approach: Client-only validation in widget
**Tried**: Validate against patient data directly in `UEMRTriagePatientDetailWidget` before RPC.
**Failed because**: Violates server authority and can desync or be bypassed in multiplayer.
**Lesson**: Keep authoritative exam validation in server RPC path.

### Approach: Keep cue fan-out in player controller
**Tried**: Server controller directly iterates nearby players and plays cues.
**Failed because**: Couples reception machine presentation behavior to controller and duplicates machine-level cue patterns.
**Lesson**: Cue proximity logic belongs to reception machine actor.

### Approach: Match against full pathology-required set (ignoring already completed exams)
**Tried**: Compare selection to total required set from pathology mapping.
**Failed because**: Conflicts with replay/reception-return flow where some required exams may already be completed.
**Lesson**: Exact matching should target remaining required exams at time of validation.

---

## Prototype Validation

### Round 1
**Tested**: Server strict exam selection equality in `AEMRPlayerController`, client result callback (`Client_NotifyReceptionValidationResult`), and widget pending/failure-reset behavior in `UEMRTriagePatientDetailWidget`.
**Worked**: Prototype compiled successfully with Rider build; server-authoritative reject/success signaling and panel-open-on-failure flow are technically feasible.
**Failed**: Cue fan-out stayed in player controller in this round, creating higher coupling than desired.
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Added explicit controller-to-widget result callback flow and pending-validation UI state.

### Round 2
**Tested**: Reception-machine-owned nearby cue broadcast (`PlayValidationCueForNearbyPlayers`) with configurable cue tags/radius, invoked from controller.
**Worked**: Prototype compiled successfully with Rider build and matches existing nearby-cue pattern used by other machines.
**Failed**: Round-2 prototype covered cue architecture only (not full end-to-end behavior).
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Moved final cue fan-out ownership from controller helper to `AEMRReceptionMachine`.

---

## Changelog

### v0
- Initial draft

### v1
- Added complete Technical Specs with authoritative strict-validation flow and UI failure-reset behavior.
- Added assumptions, rejected approaches, and prototype validation round 1.

### v2
- Added machine-owned nearby cue broadcaster design (`AEMRReceptionMachine`).
- Added prototype validation round 2 and refined cue ownership decision.

---

## Blocker
- None.
