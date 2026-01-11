# Feature: Implement Triage widget logic

## Status: APPROVED

## Requirements

### Problem
Selecting a patient in the in-world triage list currently does nothing. Players need a patient-specific in-world panel near reception to choose exams, without tying triage logic to the base machine class.

### What the Player Can Do
- Click a patient entry in the triage list to open a dedicated in-world panel for that patient (hosted by a separate actor placed near reception).
- Clicking a different patient entry updates the existing panel to that new patient.
- See that patient’s triage card on the panel.
- See four exam buttons (CT Scan, XRay, Ultrasound, Lab Analyzer); for now, clicking them does nothing.
- Close the panel via a close button.
- Multiple players can open panels for any patients at the same time.

### Acceptance Criteria
- Clicking a triage list entry opens a world panel at a dedicated actor placed near the reception machine, showing the selected patient’s triage card.
- Clicking another entry updates the panel to that patient (no extra panels spawned per player).
- The panel contains four exam buttons and a close button.
- Multiple players can open panels concurrently without blocking each other.
- If the patient leaves the waiting list while the panel is open, the panel closes and clears the patient.
- The triage list continues to work as it does now.
- The reception machine owns both the triage widget and the triage detail panel widget components.

### Out of Scope
- Implementing exam button behavior.
- Changing how patients enter the triage list.
- Redesigning existing triage UI visuals.
- Changing the global widget interaction system.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h` - triage main widget API, list binding, and exit button hook.
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp` - list population and entry lifecycle handling.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCardListEntry.h` - list entry widget containing the patient card widget.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCardListEntry.cpp` - entry setup/reset behavior.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h` - the patient card widget type shown inside entries.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCardObject.h` - list item data object (patient + UI controller).
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - world widget interaction component exists here.
- `Source/LOD/Public/Interaction/EMRHubTabletActor.h` - world widget component setup pattern (owner player, collision).
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - broadcasts `OnPatientCalled` on `OnRep_WaitingPatients` for removals.
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` - base machine class for interaction and shared machine setup.
- `Source/LOD/Public/Interaction/EMRTreatmentBed.h` - example of world widget component used on an actor.

### Existing Patterns
- Triage list is a `UCommonTileView` filled with `UEMRTriagePatientCardObject` items and `UEMRTriagePatientCardListEntry` widgets.
- World widget interaction uses `UWidgetInteractionComponent` on the player character.
- Hub tablet uses a world widget component configured for visibility tracing and local player ownership.

### Terminology
- "Triage main widget" = `UEMRCommonTriageMainWidget`
- "Patient card" = `UEMRTriagePatientCard`
- "Reception machine" = new `AEMRReceptionMachine` derived from `AEMRBaseMachine`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - new reception machine subclass with triage widget components.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - widget component setup and initial visibility.
- `Source/LOD/Public/UI/Machines/Triage/EMRCommonTriageMainWidget.h` - selection handler + reception machine resolution.
- `Source/LOD/Private/UI/Machines/Triage/EMRCommonTriageMainWidget.cpp` - update detail panel on selection + close handling.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - detail panel widget (card + buttons + close).
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - patient binding + close delegate.
- `Content/...` (UMG blueprint) - set widget classes on reception machine components in editor.

### Data Structures
```cpp
// Interaction/EMRReceptionMachine.h
UCLASS()
class LOD_API AEMRReceptionMachine : public AEMRBaseMachine
{
    GENERATED_BODY()

public:
    AEMRReceptionMachine();

    UFUNCTION(BlueprintPure, Category = "EMR|Machine|Reception")
    UWidgetComponent* GetTriageWidgetComponent() const { return TriageWidgetComponent; }

    UFUNCTION(BlueprintPure, Category = "EMR|Machine|Reception")
    UWidgetComponent* GetTriageDetailPanelWidgetComponent() const { return TriageDetailPanelWidgetComponent; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Machine|Reception")
    TObjectPtr<UWidgetComponent> TriageWidgetComponent = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Machine|Reception")
    TObjectPtr<UWidgetComponent> TriageDetailPanelWidgetComponent = nullptr;
};

// UI/Machines/Triage/EMRTriagePatientDetailWidget.h
DECLARE_MULTICAST_DELEGATE(FOnTriagePatientDetailClosed);

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRTriagePatientDetailWidget : public UCommonUserWidget
{
    GENERATED_BODY()
public:
    void SetPatient(AEMRPatient* InPatient);
    void ClearPatient();
    AEMRPatient* GetActivePatient() const { return ActivePatient.Get(); }
    FOnTriagePatientDetailClosed OnCloseRequested;
    ...
};

// UI/Machines/Triage/EMRCommonTriageMainWidget.h/.cpp
void HandlePatientSelectionChanged(UObject* Item);
void HandlePanelCloseRequested();
AEMRReceptionMachine* ResolveReceptionMachine();
```

### Implementation Steps
1. Add `AEMRReceptionMachine` (C++ class) derived from `AEMRBaseMachine`:
   - Create `TriageWidgetComponent` and `TriageDetailPanelWidgetComponent` in constructor.
   - Configure both as world-space `UWidgetComponent` (similar to `AEMRHubTabletActor`/`AEMRTreatmentBed`).
   - For `TriageDetailPanelWidgetComponent`, default to hidden + no collision in `BeginPlay` (set `SetHiddenInGame(true)` + `SetVisibility(false)`).
2. Update `UEMRCommonTriageMainWidget`:
   - Bind `CommonTileView_PatientCards->OnItemSelectionChanged()` in `NativeConstruct`, unbind in `NativeDestruct`.
   - Resolve `AEMRReceptionMachine` via `TActorIterator` (cache the first one).
   - On selection, get `TriageDetailPanelWidgetComponent` and cast its widget to `UEMRTriagePatientDetailWidget`.
   - Call `SetPatient`, set widget visibility to `Visible`, set component `SetHiddenInGame(false)`, `SetVisibility(true)`, and enable collision.
   - Bind `OnCloseRequested` to `HandlePanelCloseRequested`, which clears the patient and hides the component.
   - Clear list selection after handling so reselecting the same entry works.
3. On `OnPatientCalled`, if the active detail panel is showing that patient, call `HandlePanelCloseRequested`.
4. `HandlePanelCloseRequested` must clear the patient, set widget visibility to `Collapsed`, set component `SetHiddenInGame(true)`, `SetVisibility(false)`, and set collision to `NoCollision`.
4. Create/assign widget classes in BP:
   - `TriageWidgetComponent` uses `UEMRCommonTriageMainWidget`.
   - `TriageDetailPanelWidgetComponent` uses the new `UEMRTriagePatientDetailWidget` BP.

### WorldEvents
- Client-only UI: list selection -> reception detail panel widget update.
- Client-only UI: close button or patient removed -> hide detail panel.
- No authoritative gameplay state changes.

### Critical Constraints
- Reception machine is a subclass of `AEMRBaseMachine` and owns both widget components.
- Detail panel only becomes visible on selection; it is hidden by default.
- Panel closes/clears when the selected patient leaves the waiting list.

### Edge Cases
- No reception machine found: log warning and ignore selection.
- Detail panel widget class missing or wrong type: skip update and log.
- Selection events not firing if list selection disabled: ensure selection is enabled.
- Detail panel stays hidden due to `HiddenInGame`: explicitly toggle `SetHiddenInGame(false)` when showing.

### Acceptance Criteria
- Clicking a triage list entry shows the detail panel and updates the patient card.
- Clicking another entry updates the same panel to the new patient.
- Close button hides the panel and clears the card.
- Panel hides automatically if the patient leaves the waiting list.
- Reception machine owns the triage widget and detail panel components.

---

## Assumptions
- [x] `UEMRWaitingRoomManagerComponent::OnRep_WaitingPatients` broadcasts `OnPatientCalled` for removed patients on clients.
- [ ] `UCommonTileView::OnItemSelectionChanged` is available and fires on click in world-space widget interaction.
- [ ] `CommonTileView_PatientCards` has selection enabled in its UMG settings (or default selection mode allows selection change events).
- [ ] The NightShift map includes exactly one `AEMRReceptionMachine` instance.
- [ ] `TriageWidgetComponent` is configured to use `UEMRCommonTriageMainWidget` in BP.
- [ ] `TriageDetailPanelWidgetComponent` is configured to use the `UEMRTriagePatientDetailWidget` BP in BP.

---

## Rejected Approaches

### Approach: Generic panel host actor + interface
**Tried**: `AEMRWorldInteractableWidgetActor` with `IEMRWidgetPanelHostInterface`.
**Failed because**: Added friction in editor wiring and made panel visibility handling brittle for this use case.
**Lesson**: Use a concrete reception machine subclass with explicit widget components.

---

## Prototype Validation

### Round 1
**Tested**: Sketched `AEMRReceptionMachine` with two widget components and verified widget component configuration against `AEMRTreatmentBed`/`AEMRHubTabletActor` patterns.  
**Worked**: Widget component setup pattern is consistent with existing code.  
**Failed**: Not compiled; no runtime validation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Switched to reception-machine subclass with explicit widget components.

### Round 2
**Tested**: Prototyped triage selection handler resolving `AEMRReceptionMachine` and toggling detail panel visibility + patient binding.  
**Worked**: Selection handler signatures and waiting-room removal events match existing code.  
**Failed**: Not compiled; no runtime validation performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added explicit `SetHiddenInGame` toggles when showing/hiding the detail panel.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, and prototype validation notes.

### v2
- Added context notes for waiting room manager and hub tablet; clarified selection clearing and waiting-room binding.

### v3
- Renamed panel actor to `AEMRWorldInteractableWidgetActor` and marked it blueprint placeable/addable.

### v4
- Decoupled triage from panel actor via `IEMRWidgetPanelHostInterface`.

### v5
- Refactored to `AEMRReceptionMachine` subclass owning both triage widget components.

### v6
- Added explicit `HiddenInGame` handling for the detail panel component.

---

## Blocker

## User Feedback
- Refactor approach: create `AEMRReceptionMachine` derived from `AEMRBaseMachine`.
- Add two widget component variables: `TriageWidget` and `TriageDetailPanelWidget`.
- In blueprint, set `TriageDetailPanelWidget` to `UEMRTriagePatientDetailWidget`.
- On triage list click, simply make the detail panel visible and update the patient card.
