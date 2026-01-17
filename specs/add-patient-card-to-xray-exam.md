# Feature: add-patient-card-to-xray-exam

## Status: APPROVED

## Requirements

### Problem
Players doing an XRay exam need a clear, in-world way to see the current patient’s pathology and patience without leaving the machine or opening other UI.

### What the Player Can Do
- See a patient card displayed on the XRay machine in world space while the machine has a current patient assigned.
- Read the current patient’s pathology information and patience level from that card.
- Observe the card updating as the patient’s data changes.
- All players in the session (host and clients) see the same up-to-date patient card data.

### Acceptance Criteria
- When the XRay machine has a current patient assigned, a visible patient card appears on the machine in world space.
- The card shows pathology information and a patience level for that current patient.
- When the current patient changes, the card updates to the new patient’s data without showing stale values.
- When there is no current patient assigned, the card is hidden.
- The card is display-only (no interaction/collision).

### Out of Scope
- New UI designs or visual overhaul of the patient card.
- New interactions (clicking, opening detail panels, etc.).
- Changes to exam flow or gameplay ability logic.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` — XRay machine actor that owns the exam flow and tracks the current patient.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` — XRay machine runtime logic; updates when current patient changes.
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` — Base machine with replicated `CurrentPatient` and assignment logic.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` — Exam queue integration and patient assignment/release behavior.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h` — Patient card widget class used for triage UI.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp` — Card initialization and live updates via UI controller.
- `Source/LOD/Public/UI/Patient/EMRPatientUIController.h` — UI controller that binds to a patient and broadcasts updates.
- `Source/LOD/Private/UI/Patient/EMRPatientUIController.cpp` — Timer-driven patient UI data updates.
- `Source/LOD/Public/UI/Patient/EMRPatientUIData.h` — Contains pathologies and patience ratio fields used by the UI.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` — Example of binding a patient card to a UI controller.

### Existing Patterns
- `AEMRReceptionMachine` creates a world-space `UWidgetComponent` and configures visibility/collision in its constructor.
- `UEMRTriagePatientCard` expects `InitializeCard(patient, uiController)` and listens to `OnVitalStatsUpdated`.
- `UEMRTriagePatientDetailWidget` creates a `UEMRPatientUIController`, binds it to a patient, and calls `InitializeCard`.

### Terminology
- Current patient = the patient assigned to the machine’s exam.
- Patient card = the triage-style UI showing patient details, including pathologies and patience.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` — add widget component, UI controller cache, helper methods.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` — create/configure widget component; update on patient change; bind UI card.
- `Content/EmergencyRoom/Gameplay/Machine/XRay/BP_XRayMachine.uasset` — set widget class/transform for the new component in editor (if this BP is used).
- `Content/EmergencyRoom/Gameplay/Machine/BP_Machine_XRay.uasset` — set widget class/transform for the new component in editor (if this BP is used).
- `Content/EmergencyRoom/UI/Gameplay/Machine/Triage/WBP_Triage_PatientCard.uasset` — used as the widget class (no code change).

### Data Structures
```cpp
// EMRXRayMachine.h
class UWidgetComponent;
class UEMRPatientUIController;
class UEMRTriagePatientCard;

UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
TObjectPtr<UWidgetComponent> PatientCardWidgetComponent = nullptr;

UPROPERTY(Transient)
TObjectPtr<UEMRPatientUIController> PatientCardUIController = nullptr;

UPROPERTY(Transient)
TWeakObjectPtr<UEMRTriagePatientCard> CachedPatientCardWidget;

UPROPERTY(Transient)
TWeakObjectPtr<AEMRPatient> CachedPatientCardPatient;

void RefreshPatientCardWidget();
UEMRTriagePatientCard* ResolvePatientCardWidget();
```

### Implementation Steps
1. `EMRXRayMachine.h`: add forward declarations for `UWidgetComponent`, `UEMRPatientUIController`, `UEMRTriagePatientCard`; add new component and transient caches; add helper method declarations.
2. `EMRXRayMachine.cpp`: include `Components/WidgetComponent.h`, `Blueprint/UserWidget.h`, `UI/Patient/EMRPatientUIController.h`, and `UI/Machines/Triage/EMRTriagePatientCard.h`.
3. `AEMRXRayMachine` constructor: create `PatientCardWidgetComponent` and configure:
   - `SetWidgetSpace(EWidgetSpace::World)`
   - `SetDrawAtDesiredSize(true)`
   - `SetCollisionEnabled(ECollisionEnabled::NoCollision)`
   - `SetVisibility(false)` + `SetHiddenInGame(true)` (default hidden)
4. `BeginPlay`: if not dedicated server, call `RefreshPatientCardWidget()` after monitor setup so the widget is initialized/hidden correctly.
5. `Tick`:
   - In the non-authority branch where `CachedAssignedPatient` changes, call `RefreshPatientCardWidget()` after updating `CachedAssignedPatient`.
   - In the authority branch when `CachedAssignedPatient` changes, call `RefreshPatientCardWidget()` after updating `CachedAssignedPatient`.
6. Implement `ResolvePatientCardWidget()`:
   - If cached widget exists, return it.
   - Call `PatientCardWidgetComponent->InitWidget()` if no widget yet.
   - Cast `GetUserWidgetObject()` to `UEMRTriagePatientCard`; cache and return.
7. Implement `RefreshPatientCardWidget()`:
   - Skip on dedicated server.
   - Hide/show `PatientCardWidgetComponent` based on `CurrentPatient` validity.
   - If no patient: stop monitoring on `PatientCardUIController`, reset card, clear cached patient/controller.
   - If patient exists and changed: create `UEMRPatientUIController`, `BindToPatient(CurrentPatient)`, then call `InitializeCard`.
8. Editor step: In the XRay machine blueprint used in maps (`BP_XRayMachine` or `BP_Machine_XRay`), assign `WBP_Triage_PatientCard` to the new component and position/scale it on the machine.

### WorldEvents
- None. The widget reads replicated state (CurrentPatient + patient ASC attributes) and updates locally.

### Critical Constraints
- The patient card is display-only: collision must remain disabled and no input handling added.
- The widget is only visible when `CurrentPatient` is valid; hidden otherwise.
- Do not run UI logic on dedicated server.
- Use existing `UEMRTriagePatientCard` + `UEMRPatientUIController` patterns (no exam flow changes).

### Edge Cases
- Widget class not set on the component → card cannot initialize; keep component hidden and exit gracefully.
- `CurrentPatient` changes while a UI controller is active → stop monitoring and rebind to the new patient.
- `UEMRPatientUIController::BindToPatient` fails (missing ASC) → card remains empty; log warning from controller.
- Listen-server: ensure widget updates on the server instance (not only clients).

### Acceptance Criteria
- When the XRay machine has a current patient assigned, a visible patient card appears on the machine in world space.
- The card shows pathology information and a patience level for that current patient.
- When the current patient changes, the card updates to the new patient’s data without showing stale values.
- When there is no current patient assigned, the card is hidden.
- The card is display-only (no interaction/collision).

---

## Assumptions
- [ ] `WBP_Triage_PatientCard` is a Blueprint subclass of `UEMRTriagePatientCard` (the C++ class is abstract).
- [ ] The in-level XRay machine uses `BP_XRayMachine` (or equivalent) so the widget class/transform can be set in editor.
- [x] `UWidgetComponent->InitWidget()` provides a valid `GetUserWidgetObject()` for world-space widgets.
- [x] `UEMRPatientUIController` can be constructed on the machine actor and used by a world-space card.

---

## Rejected Approaches

### Approach: Add OnRep for CurrentPatient in `AEMRBaseMachine`
**Tried**: Considered adding a replicated notify on the base class for patient changes.  
**Failed because**: Would impact all machines and require broader refactors; the XRay machine already tracks `CurrentPatient` changes in Tick.  
**Lesson**: Use the existing `CachedAssignedPatient` diff pattern in `AEMRXRayMachine` to keep scope localized.

---

## Prototype Validation

### Round 1
**Tested**: Temporary implementation in `AEMRXRayMachine` adding a `UWidgetComponent`, `RefreshPatientCardWidget()` helper, and binding a `UEMRTriagePatientCard` via `UEMRPatientUIController`.  
**Worked**: `UWidgetComponent->InitWidget()` returned a valid `UUserWidget`; card initialization flow matched triage widgets; required includes identified (`Blueprint/UserWidget.h`, `Components/WidgetComponent.h`).  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Added explicit `InitWidget()` requirement and include list for widget access.

### Round 2
**Tested**: Re-applied the widget component + patient card binding flow with cached patient guards to avoid repeated re-init when `CurrentPatient` stays the same.  
**Worked**: Cache guard prevents redundant `InitializeCard` calls; same include requirements as Round 1.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Clarified blueprint asset targets (`BP_XRayMachine` or `BP_Machine_XRay`) and added `EMRTriagePatientDetailWidget` as a pattern reference.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation (round 1).

### v2
- Clarified blueprint asset targets and added round 2 prototype validation notes.

---

## Blocker
