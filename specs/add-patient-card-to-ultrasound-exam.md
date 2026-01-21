# Feature: add-patient-card-to-ultrasound-exam

## Status: APPROVED

## Requirements

### Problem
Players using the ultrasound machine cannot see the current patient’s pathology and related triage info while the exam is underway, making it harder to diagnose without leaving the machine or opening other UI.

### What the Player Can Do
- See a patient card displayed on the ultrasound machine in world space whenever a patient is assigned to that machine.
- Read the current patient’s pathology and patience information directly on that card.
- Observe the card update automatically when the current patient changes.
- The card is display-only and does not respond to clicks or interaction.

### Acceptance Criteria
- When the ultrasound machine has a current patient assigned, a patient card appears on the machine in world space.
- The card shows the patient’s pathology information and patience level.
- If the current patient changes, the card updates to the new patient without showing stale data.
- If there is no current patient assigned, the card is hidden.
- The card is non-interactive (no collision or input).

### Out of Scope
- Any new interactions (clicking, opening panels, etc.).
- Redesigning the patient card UI.
- Changing ultrasound exam gameplay or flow.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` — Ultrasound machine actor with current patient state and exam flow.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` — Ultrasound machine runtime logic and patient assignment changes.
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` — Base machine with replicated `CurrentPatient`.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` — Existing world-space patient card implementation on XRay machine (good pattern).
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` — XRay machine patient card widget component declarations.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h` — Patient card widget class.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp` — Card initialization and live updates.
- `Source/LOD/Public/UI/Patient/EMRPatientUIController.h` — UI controller that binds to a patient and updates UI data.
- `Source/LOD/Private/UI/Patient/EMRPatientUIController.cpp` — Timer-driven UI update flow.
- `Source/LOD/Public/UI/Patient/EMRPatientUIData.h` — Patient data fields used by the card UI.
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/BP_UltrasoundMachine.uasset` — Ultrasound machine blueprint to place the card widget.
- `Content/EmergencyRoom/UI/Gameplay/Machine/Triage/WBP_Triage_PatientCard.uasset` — Widget asset used for the card display.

### Existing Patterns
- XRay machine shows a world-space `UWidgetComponent` for a patient card and refreshes it when `CurrentPatient` changes.
- `UEMRTriagePatientCard::InitializeCard(patient, uiController)` binds to `UEMRPatientUIController` and updates via `OnVitalStatsUpdated`.
- Triage detail widgets use `UEMRPatientUIController` to bind and refresh patient data.

### Terminology
- Current patient = the patient assigned to the machine’s exam (`CurrentPatient`).
- Patient card = the triage-style UI showing name, pathology, and patience.
- Ultrasound machine = `AEMRUltrasoundMachine` / `BP_UltrasoundMachine`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` — add widget component, UI controller cache, helper methods.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` — create/configure widget component; update on patient change; bind UI card.
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/BP_UltrasoundMachine.uasset` — set widget class/transform for the new component in editor.
- `Content/EmergencyRoom/UI/Gameplay/Machine/Triage/WBP_Triage_PatientCard.uasset` — used as the widget class (no code change).

### Data Structures
```cpp
// EMRUltrasoundMachine.h
class UWidgetComponent;
class UEMRPatientUIController;
class UEMRTriagePatientCard;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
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
1. `EMRUltrasoundMachine.h`: add forward declarations for `UWidgetComponent`, `UEMRPatientUIController`, `UEMRTriagePatientCard`; add new component and transient caches; add helper method declarations.
2. `EMRUltrasoundMachine.cpp`: include `Components/WidgetComponent.h`, `Blueprint/UserWidget.h`, `UI/Patient/EMRPatientUIController.h`, and `UI/Machines/Triage/EMRTriagePatientCard.h`.
3. `AEMRUltrasoundMachine` constructor: create `PatientCardWidgetComponent` and configure:
   - `SetWidgetSpace(EWidgetSpace::World)`
   - `SetDrawAtDesiredSize(true)`
   - `SetCollisionEnabled(ECollisionEnabled::NoCollision)`
   - `SetVisibility(false)` + `SetHiddenInGame(true)` (default hidden)
4. `BeginPlay`: if not dedicated server, call `RefreshPatientCardWidget()` after screen material initialization so the widget is initialized/hidden correctly.
5. `Tick`:
   - In the non-authority branch where `CachedAssignedPatient` changes, call `RefreshPatientCardWidget()` after updating `CachedAssignedPatient`.
   - In the authority branch when `CachedAssignedPatient` changes, call `RefreshPatientCardWidget()` after resetting state and updating `CachedAssignedPatient`.
6. Implement `ResolvePatientCardWidget()`:
   - If cached widget exists, return it.
   - Call `PatientCardWidgetComponent->InitWidget()` if no widget yet.
   - Cast `GetUserWidgetObject()` to `UEMRTriagePatientCard`; cache and return.
7. Implement `RefreshPatientCardWidget()`:
   - Skip on dedicated server.
   - Hide/show `PatientCardWidgetComponent` based on `CurrentPatient` validity.
   - If no patient: stop monitoring on `PatientCardUIController`, reset card, clear cached patient/controller.
   - If patient exists and changed: create `UEMRPatientUIController`, `BindToPatient(CurrentPatient)`, then call `InitializeCard`.
8. Editor step: In `BP_UltrasoundMachine`, assign `WBP_Triage_PatientCard` to the new component and position/scale it on the machine.

### WorldEvents
- None. The widget reads replicated state (`CurrentPatient` + patient ASC attributes) and updates locally.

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
- When the ultrasound machine has a current patient assigned, a visible patient card appears on the machine in world space.
- The card shows pathology information and a patience level for that current patient.
- When the current patient changes, the card updates to the new patient’s data without showing stale values.
- When there is no current patient assigned, the card is hidden.
- The card is display-only (no interaction/collision).

---

## Assumptions
- [ ] `WBP_Triage_PatientCard` is a Blueprint subclass of `UEMRTriagePatientCard` (the C++ class is abstract).
- [ ] The in-level ultrasound machine uses `BP_UltrasoundMachine` so the widget class/transform can be set in editor.
- [x] `UWidgetComponent->InitWidget()` provides a valid `GetUserWidgetObject()` for world-space widgets.
- [x] `UEMRPatientUIController` can be constructed on the machine actor and used by a world-space card.

---

## Rejected Approaches

### Approach: Add OnRep for `CurrentPatient` in `AEMRBaseMachine`
**Tried**: Considered adding a replicated notify on the base class for patient changes.  
**Failed because**: Would impact all machines and require broader refactors; ultrasound already tracks `CurrentPatient` changes in `Tick`.  
**Lesson**: Use the existing `CachedAssignedPatient` diff pattern in `AEMRUltrasoundMachine` to keep scope localized.

---

## Prototype Validation

### Round 1
**Tested**: Temporary implementation in `AEMRUltrasoundMachine` adding a `UWidgetComponent`, `RefreshPatientCardWidget()` helper, and binding a `UEMRTriagePatientCard` via `UEMRPatientUIController`.  
**Worked**: `UWidgetComponent->InitWidget()` returned a valid `UUserWidget`; card initialization flow matched triage widgets; required includes identified (`Blueprint/UserWidget.h`, `Components/WidgetComponent.h`).  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Added explicit `InitWidget()` requirement and include list for widget access.

### Round 2
**Tested**: Re-applied the widget component + patient card binding flow with cached patient guards to avoid repeated re-init when `CurrentPatient` stays the same.  
**Worked**: Cache guard prevents redundant `InitializeCard` calls; same include requirements as round 1.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation (round 1).

### v2
- Added prototype validation (round 2).

---

## Blocker
