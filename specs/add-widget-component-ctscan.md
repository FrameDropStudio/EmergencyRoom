# Feature: add-widget-component-ctscan

## Status: APPROVED

## Requirements

### Problem
Players using or observing the CT scan machine can’t see the patient’s triage card at the machine, unlike ultrasound, so they lack at-a-glance patient info during CT scan.

### What the Player Can Do
- When a patient is assigned to the CT scan exam, all players can see that patient’s triage card displayed in-world on the CT scan machine.
- When no patient is assigned, the card is hidden.
- The card is informational only and does not affect CT scan interactions or exam flow.

### Acceptance Criteria
- The CT scan machine displays a triage patient card in-world whenever a patient is assigned to the exam.
- The card is hidden when no patient is assigned.
- The card updates to the current assigned patient and is visible to all players.
- No new inputs or interaction are required to use the card.
- Blueprint/asset setup is handled in editor by the user.

### Out of Scope
- Changing CT scan exam rules, button logic, or timing.
- New UI designs or additional patient data beyond what EMRTriagePatientCard already shows.
- Any interactive controls on the card.
- Editing .uasset files in this workflow.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` - CT scan machine actor definition (components and state).
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - CT scan machine runtime logic (patient assignment, replication hooks).
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - has a patient card widget component pattern.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - implements patient card widget setup and refresh logic.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - includes a patient card widget integration for xray.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h` - triage card widget interface.

### Existing Patterns
- Ultrasound machine owns a UWidgetComponent for the patient card, hides it when no patient, and binds a UEMRPatientUIController to keep it updated.
- XRay machine also integrates a triage patient card widget via UWidgetComponent.

### Terminology
- “Patient card” refers to UEMRTriagePatientCard (triage UI widget).
- “CT scan machine” refers to AEMRCTScanMachine / BP_CTScanMachine.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` - add patient card widget component, helper declarations, and transient UI caches.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - create widget component, refresh card on patient changes, and implement card binding helpers.
- `Content/EmergencyRoom/Gameplay/Machine/CTScan/BP_CTScanMachine.uasset` - assign `WBP_Triage_PatientCard` to the new widget component and position/scale it (handled in editor by user).

### Data Structures
```cpp
// EMRCTScanMachine.h
class UWidgetComponent;
class UEMRPatientUIController;
class UEMRTriagePatientCard;

UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Components")
TObjectPtr<UWidgetComponent> PatientCardWidgetComponent = nullptr;

private:
    void RefreshPatientCardWidget();
    UEMRTriagePatientCard* ResolvePatientCardWidget();

    UPROPERTY(Transient)
    TObjectPtr<UEMRPatientUIController> PatientCardUIController = nullptr;
    UPROPERTY(Transient)
    TWeakObjectPtr<UEMRTriagePatientCard> CachedPatientCardWidget;
    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRPatient> CachedPatientCardPatient;
```

```cpp
// EMRCTScanMachine.cpp (constructor + lifecycle)
PatientCardWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("PatientCardWidget"));
PatientCardWidgetComponent->SetupAttachment(GetRootComponent());
PatientCardWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
PatientCardWidgetComponent->SetDrawAtDesiredSize(true);
PatientCardWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
PatientCardWidgetComponent->SetVisibility(false);
PatientCardWidgetComponent->SetHiddenInGame(true);

// BeginPlay (non-dedicated)
RefreshPatientCardWidget();

// Tick (clients)
if (CachedAssignedPatient.Get() != CurrentPatient)
{
    CachedAssignedPatient = CurrentPatient;
    RefreshPatientCardWidget();
}

// Tick (server, when CurrentPatient changes)
RefreshPatientCardWidget();
```

```cpp
// EMRCTScanMachine.cpp (helpers, same pattern as XRay/Ultrasound)
void AEMRCTScanMachine::RefreshPatientCardWidget();
UEMRTriagePatientCard* AEMRCTScanMachine::ResolvePatientCardWidget();
```

### Implementation Steps
1. Update `Source/LOD/Public/Interaction/EMRCTScanMachine.h`:
   - Add forward declarations for `UWidgetComponent`, `UEMRPatientUIController`, `UEMRTriagePatientCard`.
   - Add `PatientCardWidgetComponent` under `EMR|CTScan|Components`.
   - Add helper declarations `RefreshPatientCardWidget()` / `ResolvePatientCardWidget()`.
   - Add transient caches: `PatientCardUIController`, `CachedPatientCardWidget`, `CachedPatientCardPatient`.
2. Update `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp`:
   - Include `Components/WidgetComponent.h`, `Blueprint/UserWidget.h`, `UI/Patient/EMRPatientUIController.h`, `UI/Machines/Triage/EMRTriagePatientCard.h`.
   - Create/configure `PatientCardWidgetComponent` in the constructor (world space, draw at desired size, no collision, hidden by default).
   - In `BeginPlay`, call `RefreshPatientCardWidget()` when not on dedicated server.
   - In `Tick`:
     - On clients, if `CurrentPatient` changes, update cache and refresh widget.
     - On server, when `CurrentPatient` changes (same block that resets exam state), call `RefreshPatientCardWidget()` so listen servers update their UI.
   - Implement `RefreshPatientCardWidget()` and `ResolvePatientCardWidget()` by copying the XRay/Ultrasound pattern (hide on no patient, init widget, bind `UEMRPatientUIController`, reset on unassigned).
3. Editor step (user): In `BP_CTScanMachine`, assign `WBP_Triage_PatientCard` to the new widget component and position/scale it on the machine.

### WorldEvents
- None. This feature only creates/updates a local UI widget and does not mutate authoritative gameplay state.

### Critical Constraints
- Do not alter CT scan exam flow, button logic, or patient movement.
- Patient card must be visible to all players when `CurrentPatient` is assigned.
- UI logic must not run on dedicated server.
- Editor-exposed component must use the `EMR|CTScan|Components` category.
- Do not modify `.uasset` files in this workflow; user handles editor setup.

### Edge Cases
- `PatientCardWidgetComponent` has no widget class assigned: keep hidden and avoid crashes (widget resolve returns null).
- `CurrentPatient` becomes null: hide widget, stop UI controller monitoring, reset card.
- Re-assigning the same patient: avoid redundant rebinds by caching `CachedPatientCardPatient`.
- Listen server should see the widget (non-dedicated), dedicated server should not.

### Acceptance Criteria
- The CT scan machine displays a triage patient card in-world whenever a patient is assigned.
- The card is hidden when no patient is assigned.
- The card updates to the current assigned patient and is visible to all players.
- No new inputs or interactions are added.
- No `.uasset` edits are made in this workflow.

---

## Assumptions
- [ ] `WBP_Triage_PatientCard` is a Blueprint subclass of `UEMRTriagePatientCard`.
- [ ] `BP_CTScanMachine` is the placed actor used in levels, so the widget class/transform can be set in editor.
- [ ] `CurrentPatient` replication is sufficient for all clients to update the card (no extra replication needed).

---

## Rejected Approaches

### Approach: Drive the card from `AttachedPatient`
**Tried**: Considered binding the widget to `AttachedPatient` only.  
**Failed because**: Requirement is to show the card as soon as a patient is assigned to the exam, even before they are fully attached.  
**Lesson**: Use `CurrentPatient` assignment changes as the trigger.

---

## Prototype Validation

### Round 1
**Tested**: Temporary addition of a `UWidgetComponent` and `RefreshPatientCardWidget()`/`ResolvePatientCardWidget()` to `AEMRCTScanMachine`, plus BeginPlay/Tick refresh hooks mirroring the XRay/Ultrasound pattern.  
**Worked**: The pattern integrates cleanly with existing CT scan lifecycle and mirrors proven implementations in XRay/Ultrasound.  
**Failed**: No compile/run performed in this environment.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Clarified that `CurrentPatient` (not `AttachedPatient`) is the update trigger.

### Round 2
**Tested**: Re-applied the same widget component + refresh helpers to confirm no conflicts with CT scan replication and cached patient tracking.  
**Worked**: Tick-based refresh aligns with the existing `CachedAssignedPatient` pattern and doesn’t require `OnRep_AttachedPatient`.  
**Failed**: No compile/run performed in this environment.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: None.

---

## Changelog

### v1
- Added full technical specs, assumptions, rejected approach, and prototype validation for CT scan patient card widget.

### v2
- Added second prototype validation pass; no spec changes.

---

## Blocker
