# Feature: Change Triage Widget

## Status: APPROVED

## Requirements

### Problem
Players currently receive inconsistent feedback when triage validation is rejected. If exam selection is wrong, they get failure feedback; if no exam waiting seat is available, the validate action is blocked before submission and provides no equivalent rejection feedback. Players also do not see a clear on-screen reason for rejection in the patient detail panel.

### What the Player Can Do
- The player can press Validate after choosing a patient and a triage exam choice, even when exam waiting seats are currently unavailable.
- If validation is rejected because exams are incorrect, the player gets the existing failure feedback and sees an error message explaining that reason.
- If validation is rejected for any other reason (including no available waiting seat), the player gets the same failure feedback and sees the relevant error message.
- A rejection widget appears in the patient detail UI and includes a button the player can click to dismiss/remove the message.
- The rejection messages are localizable through editor-authored `FText` fields.
- If validation succeeds, current success behavior remains unchanged.

### Acceptance Criteria
- Validate is no longer disabled solely because exam waiting seats are full.
- Attempting validation with full exam waiting seats is rejected (not accepted) and triggers the same failure cue used for other validation failures.
- Attempting validation with wrong exams is still rejected and still triggers the same failure cue.
- An error widget appears in the patient detail UI when validation is rejected.
- The error widget displays distinct messages for at least:
  - wrong exam selection
  - no available exam waiting seat
- The error widget can be dismissed by the player via its button.
- Rejection because of wrong exam resets the current exam selection.
- Rejection for any other reason does not reset the current exam selection.
- Both messages are configurable as `FText` values in editor for localization workflows.
- If multiple rejection reasons are possible, reason priority follows existing server validation order.

### Out of Scope
- Changing how required exams are calculated.
- Changing waiting seat allocation rules.
- Changing success/failure audio assets or gameplay cue definitions.
- Redesigning the full triage UI layout beyond adding rejection-message widget behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Contains current validate click flow, button enabled/disabled logic, and handling of validation results.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Declares triage detail widget state and player controller callback currently carrying only success/fail.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Server authority validation logic already rejects both wrong exam and no-seat cases and plays validation cues.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Defines reception validation delegate/RPC signatures currently exposing only `bSuccess`.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Exposes `PlayValidationCueForNearbyPlayers` used for success/failure sound feedback.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageMainWidget.cpp` - Manages patient detail panel lifecycle (open/close/reset), relevant for message reset timing.
- `Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h` - Common triage variant with optional widget bindings that may need parity if both triage flows are used.
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonButtonBase.h` - Existing CommonUI-derived button type used by triage widgets for click bindings and editor-driven labels.

### Existing Patterns
- Triage widgets bind/unbind button and delegate events in `NativeConstruct`/`NativeDestruct`.
- Validation outcome is server-authoritative in `AEMRPlayerController::Server_CompleteReceptionTask` and returned to UI via client delegate.
- UI localization-friendly text is commonly stored as editor-exposed `FText` properties in widget classes.
- Patient detail failure currently handles all failures uniformly (`bSuccess == false`) and resets selection.

### Terminology
- “Validation” = confirming triage exam assignment from reception panel.
- “Wrong exams” = player selection does not match required exams for the patient.
- “No waiting seat available” = exam queue reports all exam waiting seats full.
- “No exam needed” = explicit triage option representing no required exam.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h`
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp`
- `Source/LOD/Public/UI/Machines/Triage/EMRTriageValidationErrorWidget.h` (new)
- `Source/LOD/Private/UI/Machines/Triage/EMRTriageValidationErrorWidget.cpp` (new)

### Data Structures

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
UENUM(BlueprintType)
enum class EEMRReceptionValidationResult : uint8
{
    Success,
    WrongExamSelection,
    NoExamWaitingSeatAvailable,
    UnknownFailure
};

DECLARE_MULTICAST_DELEGATE_TwoParams(
    FOnReceptionValidationResult,
    AEMRPatient*,
    EEMRReceptionValidationResult);

UFUNCTION(Client, Reliable)
void Client_NotifyReceptionValidationResult(
    AEMRPatient* Patient,
    EEMRReceptionValidationResult Result);
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerController.cpp
void AEMRPlayerController::Server_CompleteReceptionTask_Implementation(
    AEMRPatient* Patient,
    const TArray<FGameplayTag>& Exams,
    bool bNoExamNeeded)
{
    ...
    if (!DoesReceptionSelectionMatchRequiredExams(...))
    {
        ReceptionMachine->PlayValidationCueForNearbyPlayers(false, GetPawn());
        Client_NotifyReceptionValidationResult(Patient, EEMRReceptionValidationResult::WrongExamSelection);
        return;
    }

    if (!bNoExamNeeded && ExamQueue->AreAllExamWaitingSeatsFull())
    {
        ReceptionMachine->PlayValidationCueForNearbyPlayers(false, GetPawn());
        Client_NotifyReceptionValidationResult(Patient, EEMRReceptionValidationResult::NoExamWaitingSeatAvailable);
        return;
    }

    ...
    Client_NotifyReceptionValidationResult(Patient, EEMRReceptionValidationResult::Success);
}
```

```cpp
// Source/LOD/Public/UI/Machines/Triage/EMRTriageValidationErrorWidget.h
DECLARE_MULTICAST_DELEGATE(FOnTriageValidationErrorDismissRequested);

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRTriageValidationErrorWidget : public UCommonUserWidget
{
    GENERATED_BODY()

public:
    void ShowMessage(const FText& InMessage);
    void ClearMessage();

    FOnTriageValidationErrorDismissRequested OnDismissRequested;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

private:
    void HandleDismissClicked();

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_Message = nullptr;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Dismiss = nullptr;
};
```

```cpp
// Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h
class UEMRTriageValidationErrorWidget;
enum class EEMRReceptionValidationResult : uint8;

UPROPERTY(meta = (BindWidgetOptional))
TObjectPtr<UEMRTriageValidationErrorWidget> Widget_ValidationError = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|Triage")
FText WrongExamValidationErrorText;

UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|Triage")
FText WaitingSeatUnavailableValidationErrorText;

UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|Triage")
FText GenericValidationErrorText;

void HandleReceptionValidationResult(AEMRPatient* Patient, EEMRReceptionValidationResult Result);
void ShowValidationError(EEMRReceptionValidationResult Result);
void HideValidationError();
void HandleValidationErrorDismissRequested();
```

```cpp
// Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp
void UEMRTriagePatientDetailWidget::HandleValidateClicked()
{
    ...
    // Remove client-side seat-full hard block; let server validate and send reason.
    const TArray<FGameplayTag> ExamTags = ...;
    bWaitingValidationResult = true;
    UpdateValidateButtonState();
    HideValidationError();
    PC->Server_CompleteReceptionTask(ActivePatient.Get(), ExamTags, bNoExamNeeded);
}

void UEMRTriagePatientDetailWidget::UpdateValidateButtonState()
{
    const bool bHasSelection = bNoExamNeeded || SelectedExamTags.Num() > 0;
    const bool bHasPatient = ActivePatient.IsValid();
    CommonButton_Validate->SetIsEnabled(bHasSelection && bHasPatient && !bWaitingValidationResult);
}

void UEMRTriagePatientDetailWidget::HandleReceptionValidationResult(
    AEMRPatient* Patient,
    EEMRReceptionValidationResult Result)
{
    if (!ActivePatient.IsValid() || ActivePatient.Get() != Patient)
    {
        return;
    }

    bWaitingValidationResult = false;
    if (Result == EEMRReceptionValidationResult::Success)
    {
        HideValidationError();
        OnCloseRequested.Broadcast();
        return;
    }

    if (Result == EEMRReceptionValidationResult::WrongExamSelection)
    {
        ResetExamSelection();
    }

    ShowValidationError(Result);
    UpdateValidateButtonState();
}
```

### Implementation Steps
1. Add `EEMRReceptionValidationResult` enum in `AEMRPlayerController` header and replace the reception validation delegate and client RPC signatures to include the enum result.
2. Update `Server_CompleteReceptionTask` to report precise result reasons:
   - `WrongExamSelection` for mismatch against required exams.
   - `NoExamWaitingSeatAvailable` for seat-capacity rejection.
   - `Success` after successful queue/treatment routing.
3. Add new `UEMRTriageValidationErrorWidget` class with:
   - message text binding,
   - dismiss button binding,
   - `ShowMessage/ClearMessage` API,
   - dismissal delegate.
4. Update `UEMRTriagePatientDetailWidget` to bind an optional validation error child widget and expose editor-driven localized `FText` fields for wrong-exam / no-seat / generic messages.
5. Remove client-side seat-capacity gating from `HandleValidateClicked` and `UpdateValidateButtonState` so the Validate button stays enabled when a patient and selection are present.
6. On validation result callback:
   - close panel on `Success`.
   - on `WrongExamSelection`, reset selection and show wrong-exam message.
   - on any other failure reason, keep selection and show corresponding message.
7. Clear/hide the error widget when:
   - a new patient is set,
   - patient is cleared/closed,
   - player dismisses the error,
   - validation succeeds.
8. Blueprint wiring step in triage patient detail widget asset:
   - Add/bind `Widget_ValidationError` (or compatible subclass) in the panel layout.
   - Assign localized `FText` values in editor for `WrongExamValidationErrorText` and `WaitingSeatUnavailableValidationErrorText`.
   - Ensure dismiss button is present in the error widget blueprint.
9. Validate compile and runtime behavior in PIE multiplayer (host + client) with both rejection scenarios.

### WorldEvents
- No new WorldEvent channels are introduced.
- Authoritative reception validation remains on server in `AEMRPlayerController::Server_CompleteReceptionTask`.
- UI remains a consumer of replicated/client RPC feedback and does not mutate authoritative gameplay state directly.
- Existing success/failure cue dispatch on `AEMRReceptionMachine::PlayValidationCueForNearbyPlayers` remains unchanged.

### Critical Constraints
- All acceptance/rejection decisions remain server-authoritative; clients only submit and display outcomes.
- Failure-reason priority must remain aligned with server check order (wrong exam before seat availability).
- Validate button must not be disabled by seat-capacity state.
- Wrong-exam failures must reset selection; non-wrong-exam failures must preserve current selection.
- New editor-exposed UPROPERTY fields must remain under `EMR` category hierarchy.
- Error widget must be optional-safe (`BindWidgetOptional`) to avoid hard crashes if blueprint wiring is incomplete.

### Edge Cases
- Validation result callback received for a non-active patient: ignore.
- Error widget not present in blueprint: submission and sounds still work; only inline message display is skipped.
- Scenario-specific `FText` empty in editor: fallback to `GenericValidationErrorText`; if still empty, hide message instead of showing blank text.
- Repeated validation failures should update message content without requiring panel reopen.
- Dismiss button click must only hide message and must not alter current exam selection.
- If server later adds new rejection reasons, UI should treat them as non-wrong-exam (no reset) and show generic message.

### Acceptance Criteria
- Validate remains enabled when patient + selection are valid, even while all exam waiting seats are full.
- Submitting while seats are full rejects on server, plays existing failure cue, and displays the no-seat rejection message.
- Submitting wrong exams rejects on server, plays existing failure cue, resets selection, and displays wrong-exam rejection message.
- Submitting with valid selection under available capacity succeeds and retains current close-success behavior.
- Player can dismiss rejection widget with its button.
- Non-wrong-exam rejection does not reset selected exam buttons.
- Compile succeeds for modified triage/player-controller files and new error widget files.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `OnReceptionValidationResult` is only consumed by triage detail widget in current codebase, so changing delegate payload from `bool` to enum has limited blast radius.
- [x] Server currently computes distinct failure branches for wrong exam and seat capacity, enabling deterministic failure reason mapping without new gameplay systems.
- [x] A `UCommonUserWidget` with optional `UCommonTextBlock` + `UEMRFrontendCommonButtonBase` bindings compiles and supports dismissal callbacks for this UI use-case.
- [ ] Runtime triage detail widget blueprint used in all target maps can be updated to include/bind `Widget_ValidationError` and localized message texts.
- [ ] Host/client PIE verification confirms identical audible failure cue behavior and UI message behavior for both rejection reasons.

## Rejected Approaches

### Approach: Keep client-side seat-capacity gate and show local message without server request
**Tried**: Continue returning early in `HandleValidateClicked` when exam waiting seats are full, and only show an error locally.  
**Failed because**: This bypasses server rejection flow and prevents the existing server-side failure cue behavior from firing consistently in that scenario.  
**Lesson**: Keep a single rejection authority path through the server callback for consistency.

### Approach: Keep `bool bSuccess` callback and infer reason client-side after failure
**Tried**: Retain existing callback shape and derive reason by re-querying seat availability on client when `bSuccess == false`.  
**Failed because**: It is race-prone and cannot reliably distinguish all failure causes (including future reasons) at callback time.  
**Lesson**: Pass explicit failure reason from server to UI.

### Approach: Show errors with ad-hoc text blocks directly in detail widget (no dedicated error widget)
**Tried**: Model rejection as direct `CommonTextBlock` state toggling in `UEMRTriagePatientDetailWidget`.  
**Failed because**: Requirement explicitly calls for a dedicated dismissible widget and this approach couples message UI behavior to the parent widget too tightly.  
**Lesson**: Use a focused child widget with its own dismiss lifecycle.

## Prototype Validation

### Round 1
**Tested**: Temporary code prototype that replaced reception validation result payload (`bool`) with `EEMRReceptionValidationResult` and removed validate-button seat-capacity gating in triage detail widget.  
**Worked**: Targeted Rider MCP build succeeded for modified player-controller and triage-detail files; enum payload and callback signature changes are compile-feasible.  
**Failed**: No runtime/PIE behavior validation in this architecture phase.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Locked in explicit server-to-UI failure reason propagation and button enablement change.

### Round 2
**Tested**: Temporary code prototype adding `UEMRTriageValidationErrorWidget` (dismiss button + message text) and integrating it into triage detail widget with localized `FText` fields and reason-based display behavior.  
**Worked**: Targeted Rider MCP build succeeded including new widget files; optional binding + dismiss delegate wiring is compile-feasible.  
**Failed**: Blueprint asset wiring and in-game UX behavior remain unverified until implementation/playtest.  
**Wrong Assumptions**: Assumption that ad-hoc parent-text handling would be sufficient was invalidated by requirement for a dedicated dismissible child widget.  
**Spec Changes**: Finalized dedicated error-widget architecture and added explicit blueprint wiring step + message fallback behavior.

## Changelog
- v0.1: Added complete Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- v0.2: Added dedicated error-widget design, Round 2 prototype findings, and finalized implementation order/fallback rules.
- v0.2-note: `specs/README.md` is not present in this repository; architecture pass used established spec conventions from existing files.
