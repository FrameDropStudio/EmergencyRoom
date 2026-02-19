# Feature: add-sfx-to-labanalyzer

## Status: APPROVED

## Requirements

### Problem
The Lab Analyzer currently lacks clear feedback in two high-friction cases:
1) trash attempts on tubes do not give the intended differentiated audio response, and
2) Start-button failures do not show clear, persistent machine-side error text for everyone nearby.

### What the Player Can Do
- When a player tries to trash a patient tube, they hear a local trash-attempt SFX.
- When a player tries to trash a balance tube (which remains non-trashable), they hear a different local rejected SFX.
- When the Start button is pressed while the lid is not closed, an error message appears on the Lab Analyzer widget.
- When the Start button is pressed while the machine is not balanced, a different error message appears on the Lab Analyzer widget.
- The displayed Lab Analyzer error message is visible to all players.
- Any currently shown Lab Analyzer error message is cleared on the next Start-button click (then updated based on the new result of that click).

### Acceptance Criteria
- Patient-tube trash attempts trigger the configured patient-tube trash SFX.
- Balance-tube trash attempts trigger a different configured rejected SFX, and the balance tube is still not trashed.
- The two trash-attempt SFX are distinct.
- Start click with open lid shows the lid not closed message.
- Start click with lid closed but invalid balance shows the not balanced message.
- Error message is shown on the machine widget in world space and is visible to all players.
- On every Start click, previous error text is cleared before applying the new outcome (new error or no error).

### Out of Scope
- Changing tube trash rules (balance tube remains non-trashable).
- Changing exam execution logic, balancing logic, or tube spawning.
- Changing Reception-machine gameplay behavior.
- Broader UI redesign outside Lab Analyzer error display needs.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Declares Start/lid handling, cue tags, and replicated machine state.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Implements Start validation and nearby cue dispatch, and is the best host for replicated error-state -> widget refresh logic.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - Exposes `IsBalanceTube()` and `CanBeTrashed()` behavior boundaries.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Enforces balance tubes as non-trashable.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` - Server-authoritative trash-attempt flow and best insertion point for attempt-based local cue playback.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Sends Start button presses through server RPC to machine authority.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Existing world widget component setup pattern on machine actors.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriageValidationErrorWidget.h` - Existing message widget behavior pattern (`ShowMessage` / `ClearMessage`) used as UX reference.

### Existing Patterns
- Interaction authority is server-side; clients receive replicated machine state and local cues via ASC gameplay cues.
- Rejection/error UX is message-driven (`ShowMessage` / `ClearMessage`) instead of silent failures.
- World-space machine widgets are created with `UWidgetComponent` and managed via explicit visibility/state updates.
- Repeated UI pulses for identical state often use a replicated counter/revision pattern to guarantee `OnRep` refresh.

### Terminology
- Patient tube: tube tied to a patient exam flow.
- Balance tube: special tube used to satisfy rotor balance and never trashable.
- Start rejected: Start press fails due to preconditions.
- Operator: seated player controlling this Lab Analyzer instance.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h`
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp`
- `Source/LOD/Public/UI/Machines/LabAnalyzer/EMRLabAnalyzerValidationErrorWidget.h` (new)
- `Source/LOD/Private/UI/Machines/LabAnalyzer/EMRLabAnalyzerValidationErrorWidget.cpp` (new)

### Data Structures

```cpp
// Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h
UENUM()
enum class EEMRLabAnalyzerStartValidationError : uint8
{
    None,
    LidOpen,
    Unbalanced
};

UPROPERTY(ReplicatedUsing = OnRep_StartValidationFeedback, VisibleAnywhere, Category = "EMR|LabAnalyzer|State")
EEMRLabAnalyzerStartValidationError StartValidationError = EEMRLabAnalyzerStartValidationError::None;

UPROPERTY(ReplicatedUsing = OnRep_StartValidationFeedback, VisibleAnywhere, Category = "EMR|LabAnalyzer|State")
uint8 StartValidationFeedbackRevision = 0;

UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
TObjectPtr<UWidgetComponent> StartValidationErrorWidgetComponent = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|UI")
FText LidOpenValidationErrorText;

UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|UI")
FText UnbalancedValidationErrorText;

UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
FGameplayTag TrashPatientTubeCueTag;

UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
FGameplayTag TrashBalanceTubeRejectedCueTag;

void PlayTrashAttemptCue(AEMRPlayerCharacter* Player, bool bBalanceTubeAttempt);
void SetStartValidationError(EEMRLabAnalyzerStartValidationError NewError);
void RefreshStartValidationErrorWidget();

UFUNCTION()
void OnRep_StartValidationFeedback();
```

```cpp
// Source/LOD/Public/UI/Machines/LabAnalyzer/EMRLabAnalyzerValidationErrorWidget.h
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRLabAnalyzerValidationErrorWidget : public UCommonUserWidget
{
    GENERATED_BODY()

public:
    void ShowMessage(const FText& InMessage);
    void ClearMessage();

protected:
    virtual void NativeConstruct() override;

private:
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_Message = nullptr;
};
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp
if (Cast<AEMRLabAnalyzerTrash>(TargetActor))
{
    if (Tube->IsBalanceTube())
    {
        if (OperatorMachine)
        {
            OperatorMachine->PlayTrashAttemptCue(Player, true);
        }
        EndAbility(...);
        return;
    }

    if (!Tube->CanBeTrashed())
    {
        EndAbility(...);
        return;
    }

    if (OperatorMachine)
    {
        OperatorMachine->PlayTrashAttemptCue(Player, false);
    }

    Tube->Destroy();
    EndAbility(...);
    return;
}
```

### Implementation Steps
1. Add Lab Analyzer Start validation replicated UI state:
   - Add `EEMRLabAnalyzerStartValidationError` enum, replicated error field, and replicated revision counter in `AEMRLabAnalyzerMachine`.
   - Add `OnRep_StartValidationFeedback()` and register both fields in `GetLifetimeReplicatedProps`.
2. Add world-space Lab Analyzer validation-error widget support:
   - Create `StartValidationErrorWidgetComponent` in Lab Analyzer constructor with world-space and no-collision settings.
   - Add `RefreshStartValidationErrorWidget()` to resolve widget object and map replicated error state to message text.
   - Call widget refresh on BeginPlay (non-dedicated) and in `OnRep_StartValidationFeedback`.
3. Implement Start-button error lifecycle exactly per requirement:
   - At the top of `HandleStartButtonPressed`, clear prior error with `SetStartValidationError(None)`.
   - If lid is open, set `LidOpen` and reject.
   - If unbalanced or no patient tube, set `Unbalanced` and reject.
   - If Start is valid, keep `None` (message remains hidden).
4. Add local trash-attempt cue plumbing on machine:
   - Add two configurable gameplay cue tags: patient-trash-attempt and balance-trash-rejected-attempt.
   - Implement `PlayTrashAttemptCue(Player, bBalanceTubeAttempt)` using existing per-player cue execution path.
5. Update server tube-use ability trash branch:
   - On balance tube trash attempt: play balance reject cue for the acting player, do not destroy tube.
   - On valid patient tube trash: play patient-trash cue for the acting player, destroy tube.
   - Keep existing authority checks and existing non-trashable patient behavior unchanged.
6. Add dedicated widget class for low coupling:
   - Create `UEMRLabAnalyzerValidationErrorWidget` with `ShowMessage`/`ClearMessage` and optional message text binding.
   - Keep this widget independent from triage-specific dismiss semantics.
7. Content wiring step (required after code):
   - Assign `StartValidationErrorWidgetComponent` widget class to a Lab Analyzer world-widget blueprint based on `UEMRLabAnalyzerValidationErrorWidget`.
   - Configure `LidOpenValidationErrorText` and `UnbalancedValidationErrorText` on the Lab Analyzer actor/blueprint.
   - Configure `TrashPatientTubeCueTag` and `TrashBalanceTubeRejectedCueTag` cue tags.

### WorldEvents
- No new gameplay event tags or new WorldEvent channels are introduced.
- Existing event flow remains:
  - Tube usage event `EMR.Event.LabAnalyzer.UseTube` still drives server ability activation.
  - Machine Start handling remains server-authoritative from player RPC path.
- New behavior is state/UI propagation through replication plus per-player cue execution:
  - Publisher: `AEMRLabAnalyzerMachine` authoritative state mutations.
  - Subscriber/render side: clients via `OnRep_StartValidationFeedback` and world widget text update.

### Critical Constraints
- All gameplay-authoritative decisions remain server-side (`HandleStartButtonPressed`, tube trash decisions).
- UI widget must never mutate gameplay state directly.
- Balance tubes remain non-trashable in all branches.
- Error text visibility must be shared for all clients (replicated machine state driving world widget).
- Error message clear-on-next-start-click must happen before evaluating the next rejection reason.
- New editor-exposed properties remain under parent category `EMR`.

### Edge Cases
- Start clicked while already spinning:
  - Previous error is cleared first; no new lid/unbalanced error is shown unless those branches are hit.
- Repeated same rejection reason on consecutive Start clicks:
  - Revision counter increments each click so clients refresh even when enum value repeats.
- Widget class not assigned on component:
  - No crash; refresh exits safely and gameplay still works.
- Error text fields empty:
  - Widget clears/collapses instead of showing blank string.
- Ability resolves without valid operator machine reference:
  - Trash logic continues; cue playback is skipped safely.
- Dedicated server:
  - No widget object access path executed.

### Acceptance Criteria
- Trying to trash a balance tube plays the dedicated reject cue for the local acting player and tube stays in world.
- Trashing a valid patient tube plays the patient-trash cue for the local acting player.
- Start press with lid open displays lid-open message on machine world widget for all players.
- Start press with unbalanced/no-patient-tube displays unbalanced message on machine world widget for all players.
- Any prior displayed message is cleared on the next Start click before applying the result of that click.
- Feature compiles successfully.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Lab Analyzer machine can host an additional `UWidgetComponent` without framework-level constraints.
- [x] Replicated enum + revision counter pattern is compile-feasible for forcing repeated UI refresh on identical values.
- [x] Tube-use ability has access to acting player and operator machine context sufficient for per-player cue execution.
- [x] A dedicated Lab Analyzer validation widget class (`UCommonUserWidget` + optional message text block) compiles in current module dependencies.
- [ ] Existing Lab Analyzer blueprint archetypes/maps can be updated to assign widget class and configure new message/cue fields.
- [ ] Gameplay cue assets/tags for new trash SFX are already authored and available for assignment.

## Rejected Approaches

### Approach: Reuse `UEMRTriageValidationErrorWidget` directly on Lab Analyzer
**Tried**: Prototyped widget refresh using existing triage error widget class on the machine widget component.  
**Failed because**: Compile-feasible but tightly couples Lab Analyzer machine flow to triage-specific UI semantics (dismiss behavior and naming).  
**Lesson**: Use a dedicated Lab Analyzer world-widget class while keeping the same show/clear message pattern.

### Approach: Replicate only error enum without revision counter
**Tried**: Considered enum-only replicated state.  
**Failed because**: Repeating the same rejection reason on consecutive clicks may not trigger client refresh/on-rep behavior.  
**Lesson**: Keep a replicated revision counter to force deterministic widget refresh on each click.

### Approach: Play trash attempt sounds directly from client input path
**Tried**: Considered client-only local SFX emission from trace/input handling.  
**Failed because**: Input path is not authoritative and could diverge from actual server trash acceptance/rejection outcomes.  
**Lesson**: Keep trash-attempt cue decision in server ability path and emit per-player cue from authoritative context.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added per-player trash-attempt cue routing in `UEMRGameplayAbility_UseLabAnalyzerTube` and added replicated Start-error state + machine widget update plumbing in `AEMRLabAnalyzerMachine`.  
**Worked**: Targeted Rider build succeeded for modified Lab Analyzer machine/ability files; authority flow and replication signatures are compile-feasible.  
**Failed**: Temporary version reused triage widget class, which increased UI coupling. Runtime PIE was not executed in architecture phase.  
**Wrong Assumptions**: Assumption that triage error widget reuse was an acceptable long-term boundary was invalidated by coupling concerns.  
**Spec Changes**: Switched final UI plan to a dedicated Lab Analyzer validation widget class.

### Round 2
**Tested**: Temporary prototype added dedicated `UEMRLabAnalyzerValidationErrorWidget` and switched machine widget refresh casting to this class while keeping replicated error-state and cue flow.  
**Worked**: Targeted Rider build succeeded for machine, ability, and new widget files; low-coupling widget architecture is compile-feasible.  
**Failed**: Runtime/PIE behavior and content wiring were not validated during architecture phase.  
**Wrong Assumptions**: None newly invalidated in this round.  
**Spec Changes**: Finalized dedicated widget class, explicit content wiring step, and revision-counter requirement.

## Changelog
- v0.1: Added DRAFT requirements/context notes from Designer phase.
- v0.2: Added full Technical Specs, constraints, assumptions, rejected approaches, and Prototype Validation rounds.
- v0.2-note: `specs/README.md` is missing in this repository; spec format follows existing local conventions.
