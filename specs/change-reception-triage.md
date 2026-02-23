# Feature: Change reception triage

## Status: APPROVED

## Requirements

### Problem
Players can currently assign exams at reception, but downstream patient folder/card displays (exam machines and treatment beds) always reveal patient information once a patient is assigned. The player needs explicit control over whether a patient is registered for folder visibility, with a clear hidden-information state when not registered.

### What the Player Can Do
- In the reception triage patient detail panel (where exams are selected), the player can use a new registration checkbox before validating.
- The registration checkbox is unchecked by default.
- If the player checks the checkbox and validates, downstream folder/card displays show the patient folder information normally.
- If the player leaves the checkbox unchecked and validates, downstream folder/card displays show an empty folder/card with a clear `Not Registered` message.
- When a patient is not registered, all patient information is hidden in the folder/card display (identity, portrait, medical info, and vitals).
- This applies to patients sent to exams and to patients sent directly to treatment (no exam needed).
- The treatment bed folder should follow the same behavior as exam machine folder/card displays.
- The feature is UI-only and does not change routing, validation rules, or any other gameplay outcomes.

### Acceptance Criteria
- A registration checkbox exists in the reception patient detail panel.
- The checkbox defaults to unchecked each time a patient is opened for triage assignment.
- Validating with the checkbox checked preserves current behavior: supported exam machines and treatment bed folder displays show patient data.
- Validating with the checkbox unchecked shows an empty folder/card state with `Not Registered` on supported exam machines and treatment bed folder displays.
- In the unregistered state, no patient information is visible (name, age, portrait, pathologies, symptoms, vitals, etc.).
- Triage validation and routing still work exactly as before (exam queue vs direct treatment), independent of checkbox state.
- Current supported machines/folders (XRay, CTScan, Ultrasound, treatment bed folder/displays) all respect the same registration state.
- The implementation supports reuse by future exam machines that need a patient folder/card display.

### Out of Scope
- Changing exam validation correctness rules.
- Changing patient diagnosis/pathology generation.
- Adding gameplay penalties, scoring effects, or progression consequences for not registering a patient.
- Adding new exam machines.
- Large visual redesign of existing folder/card widgets beyond the new unregistered display state.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Reception detail panel widget class where exam selection and validate action are defined; likely where the new checkbox binds in.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Current triage UI flow (exam selection state + validate button) and call to `Server_CompleteReceptionTask(...)`.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Server RPC signature for completing reception task and validation result delegate used by triage UI.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Server-authoritative reception validation/routing flow (`AddPatientToExamQueue` / `BypassExamQueueToTreatment`).
- `Source/LOD/Public/UI/Patient/EMRPatientUIController.h` - Shared patient UI data source abstraction used by folder/card widgets.
- `Source/LOD/Private/UI/Patient/EMRPatientUIController.cpp` - Currently always builds full patient UI data (no registration/privacy gate).
- `Source/LOD/Public/UI/Patient/EMRPatientUIData.h` - Patient UI payload struct; currently has no registration visibility state field.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h` - Compact card widget used on exam machines and treatment-bed folder views.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp` - Compact card rendering path; currently clears only when no patient, not for an explicit unregistered state.
- `Source/LOD/Public/UI/Patient/EMRPatientFolderWidget.h` - Full patient folder widget used in treatment screen UI.
- `Source/LOD/Private/UI/Patient/EMRPatientFolderWidget.cpp` - Full folder rendering path; currently expects valid UI data and has no explicit `Not Registered` UI state.
- `Source/LOD/Private/UI/Machines/TreatmentBed/EMRTreatmentScreenWidget.cpp` - Treatment bed screen binds `UEMRPatientFolderWidget` using `UEMRPatientUIController`.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - XRay machine patient card widget flow binds directly from `CurrentPatient`.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - CTScan machine patient card widget flow binds directly from `CurrentPatient`.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Ultrasound machine patient card widget flow binds directly from `CurrentPatient`.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - Treatment bed folder (world/first-person card) directly binds patient data and resets card on no patient.

### Existing Patterns
- Reception triage UI stores local selection state, then calls a server RPC on `AEMRPlayerController` to validate and route the patient.
- Downstream exam/treatment displays infer "show folder data" from assigned patient presence and create a fresh `UEMRPatientUIController`.
- `UEMRTriagePatientCard` and `UEMRPatientFolderWidget` both render from `UEMRPatientUIController` updates.
- Current reset behavior is "no patient => blank"; there is no "patient assigned but intentionally hidden/unregistered" state.
- XRay/CTScan/Ultrasound contain similar duplicated patient-card update flows, which matters for future reuse/extensibility.

### Terminology
- **Reception triage / patient detail panel**: Reception UI where the player selects exams and validates a patient.
- **Validate**: Finalizes triage and routes the patient into exams or treatment.
- **Registered (new)**: Player-chosen state at reception controlling whether downstream folder/card displays reveal patient information.
- **Unregistered**: Patient is still routed normally, but downstream folder/card displays show `Not Registered` and hide all patient information.
- **Patient card / folder**: The visible patient info UI shown on exam machines and treatment beds (compact card and/or full folder variants).

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h`
  - Add checkbox binding/member state for patient registration selection (default unchecked per patient).
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp`
  - Bind checkbox events, reset state on patient changes, and pass registration bool into reception validation RPC.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h`
  - Extend `Server_CompleteReceptionTask(...)` RPC signature with a registration bool.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
  - Set server-authoritative patient folder registration state before routing patient to exam queue or treatment.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h`
  - Add replicated patient folder registration flag + getter/setter API; keep ownership server-side.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp`
  - Replicate new flag and reset it in pooled-patient lifecycle.
- `Source/LOD/Public/UI/Patient/EMRPatientUIData.h`
  - Add UI-facing registration visibility flag used by card/folder widgets.
- `Source/LOD/Private/UI/Patient/EMRPatientUIController.cpp`
  - Populate the UI-facing registration flag from replicated patient state.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h`
  - Add unregistered display config (e.g., `NotRegisteredText`) and helper(s) so severity border does not leak in unregistered state.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp`
  - Render explicit unregistered state (hide/clear all patient info + show `Not Registered` text).
- `Source/LOD/Public/UI/Patient/EMRPatientFolderWidget.h`
  - Add unregistered display config (e.g., `NotRegisteredText`) and optional widget bindings/helpers if needed.
- `Source/LOD/Private/UI/Patient/EMRPatientFolderWidget.cpp`
  - Render explicit unregistered state (hide/clear all patient info + show `Not Registered` text).
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp`
  - No code change expected; validate that existing `UEMRTriagePatientCard` path automatically respects new UI flag.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp`
  - No code change expected; validate shared card behavior covers CT.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp`
  - No code change expected; validate shared card behavior covers Ultrasound.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp`
  - No code change expected; validate shared `UEMRTriagePatientCard` path covers treatment-bed folder (world + first-person).
- `Source/LOD/Private/UI/Machines/TreatmentBed/EMRTreatmentScreenWidget.cpp`
  - No code change expected; validate `UEMRPatientFolderWidget` path covers treatment bed screen.

### Data Structures

```cpp
// Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h
class UCheckBox;

UPROPERTY(meta = (BindWidgetOptional))
TObjectPtr<UCheckBox> CheckBox_RegisterPatientFolder = nullptr;

UPROPERTY()
bool bRegisterPatientFolder = false; // must reset to false for each patient open/clear

UFUNCTION()
void HandleRegisterPatientFolderCheckStateChanged(bool bIsChecked);

void ResetRegisterPatientFolderSelection();
void UpdateRegisterPatientFolderCheckboxState();
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
UFUNCTION(Server, Reliable)
void Server_CompleteReceptionTask(
    AEMRPatient* Patient,
    const TArray<FGameplayTag>& Exams,
    bool bNoExamNeeded,
    bool bRegisterPatientFolder);
```

```cpp
// Source/LOD/Public/Characters/Patient/EMRPatient.h
UFUNCTION(BlueprintPure, Category = "EMR|Patient|UI")
bool IsFolderDisplayRegistered() const { return bFolderDisplayRegistered; }

UFUNCTION(BlueprintCallable, Category = "EMR|Patient|UI")
void SetFolderDisplayRegistered(bool bInRegistered);

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "EMR|Patient|UI", meta = (AllowPrivateAccess = "true"))
bool bFolderDisplayRegistered = false;
```

```cpp
// Source/LOD/Public/UI/Patient/EMRPatientUIData.h
UPROPERTY(BlueprintReadOnly, Category = "EMR|UI|Visibility")
bool bFolderDisplayRegistered = false;
```

```cpp
// Source/LOD/Private/UI/Patient/EMRPatientUIController.cpp
UIData.bFolderDisplayRegistered = Patient->IsFolderDisplayRegistered();
```

```cpp
// Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp
if (!UIData.bFolderDisplayRegistered)
{
    // Clear all patient info fields (name/age/blood/symptoms/pathologies/portrait/patience).
    // Force severity border hidden/transparent in this state.
    // Show NotRegisteredText (fallback to name field if no dedicated widget binding exists).
    return;
}

// Important: UpdateSeverityBorder() must not re-apply severity colors when unregistered.
// Either gate UpdateSeverityBorder() itself or move/gate the InitializeCard() call order.
```

```cpp
// Source/LOD/Private/UI/Patient/EMRPatientFolderWidget.cpp
if (!UIData.bFolderDisplayRegistered)
{
    // Clear all patient info fields (identity/medical/vitals/progress).
    // Show NotRegisteredText (fallback to full-name field if no dedicated widget binding exists).
    BP_OnPostVitalStatsUpdated(UIData);
    return;
}
```

### Implementation Steps
1. Add a server-authoritative, replicated `bFolderDisplayRegistered` flag to `AEMRPatient` with getter/setter and reset it to `false` in `ResetForPooling()`.
2. Extend `AEMRPlayerController::Server_CompleteReceptionTask(...)` with `bRegisterPatientFolder` and set the patient flag on the server before calling `AddPatientToExamQueue(...)` or `BypassExamQueueToTreatment(...)`.
3. Add registration checkbox support in `UEMRTriagePatientDetailWidget`:
   - optional `UCheckBox` bind,
   - local `bRegisterPatientFolder` state,
   - default unchecked,
   - reset on `SetPatient()` and `ClearPatient()`,
   - pass value to the server RPC in `HandleValidateClicked()`.
4. Extend `FEMRPatientUIData` with a visibility/registration flag and populate it in `UEMRPatientUIController::GetPatientUIData()` from `AEMRPatient`.
5. Update `UEMRTriagePatientCard` to support an explicit unregistered state:
   - clear all patient-identifying and medical UI values,
   - clear portrait and severity/patience visuals (these are also patient info),
   - show `Not Registered` text,
   - prevent `UpdateSeverityBorder()` from reapplying severity color after the first UI update in `InitializeCard()` (severity is hidden info),
   - preserve existing reset behavior for "no patient assigned".
6. Update `UEMRPatientFolderWidget` to support the same explicit unregistered state:
   - clear all identity/medical/vitals/progress values,
   - show `Not Registered` text,
   - keep existing cleanup/reset behavior for "no patient assigned".
7. Use a low-coupling compatibility strategy for current and future machines:
   - current XRay/CT/Ultrasound and treatment-bed folder flows require no per-machine branching because they already use `UEMRTriagePatientCard` + `UEMRPatientUIController`,
   - treatment screen requires no machine logic change because it already uses `UEMRPatientFolderWidget`,
   - future exam machines get the behavior automatically if they use these shared widgets + `UEMRPatientUIController`.
8. Add editor-side widget bindings (checkbox in reception detail panel; optional dedicated `Not Registered` label/panel widgets if desired) and keep a code fallback so missing optional widgets does not crash.
9. Build touched files/project to validate compile.

### WorldEvents
- No new gameplay tags, gameplay events, or message-router channels are introduced.
- No changes to exam routing logic or treatment routing logic.
- Server-authoritative state mutation:
  - `AEMRPlayerController::Server_CompleteReceptionTask(...)` sets `AEMRPatient::bFolderDisplayRegistered` on the server before queue/treatment routing.
- Replication:
  - `AEMRPatient::bFolderDisplayRegistered` replicates to clients and is read by UI via `UEMRPatientUIController`.
- UI read path:
  - `UEMRPatientUIController::OnVitalStatsUpdated` continues to drive widgets, now including registration visibility state in the payload.

### Critical Constraints
- Registration checkbox must default to unchecked every time a patient is opened in reception triage.
- The feature must not change validation correctness, seat availability checks, or routing outcomes.
- `bFolderDisplayRegistered` must be written only on the server (authoritative path).
- Pooled/reused patients must reset registration state to `false` to prevent state leakage across patients.
- Unregistered UI state must hide all patient information (identity, portrait, medical info, vitals, progress/severity indicators).
- "No patient assigned" behavior and "unregistered assigned patient" behavior must remain distinct states.
- Avoid per-machine duplicated logic for XRay/CT/Ultrasound/treatment bed folder when shared widget/UI-controller path can enforce the rule.

### Edge Cases
- Reception detail panel widget blueprint lacks the new checkbox binding:
  - C++ must fail safe (state remains false / unchecked) and not crash.
- Player closes/reopens a patient detail panel after previously checking the box:
  - registration checkbox state resets to unchecked for the newly opened patient.
- Patient goes directly to treatment (`No exam needed`) while unchecked:
  - treatment bed folder/screen still shows `Not Registered`.
- Pooled patient was previously registered in an earlier run:
  - reset path must clear registration state before reuse.
- Widget receives valid patient data but unregistered flag false:
  - UI must render the explicit `Not Registered` state instead of logging invalid-data warnings or showing stale values.
- `UEMRTriagePatientCard::InitializeCard()` first-update path:
  - severity border must not be re-applied after unregistered rendering (no severity color leak).
- Optional dedicated "Not Registered" widget elements are absent in legacy widget blueprints:
  - fallback text placement in existing title/name field still satisfies functionality.

### Acceptance Criteria
- Reception triage patient detail panel supports a registration checkbox that defaults to unchecked.
- Validating checked patients preserves current downstream folder/card visibility behavior.
- Validating unchecked patients shows `Not Registered` and hides all patient info on XRay, CTScan, Ultrasound, treatment-bed folder (world and first-person), and treatment-bed screen folder widgets.
- Exam/treatment routing behavior remains unchanged.
- Pooled patient reuse cannot leak prior registration state.
- Touched code compiles.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRPatient` is already replicated and has a pooled reset path (`ResetForPooling`) suitable for storing/resetting a UI-only registration flag.
- [x] `Server_CompleteReceptionTask(...)` is the authoritative reception commit point for both exam and no-exam-to-treatment routing.
- [x] Current XRay/CTScan/Ultrasound exam-machine folder displays and treatment-bed folder displays use `UEMRTriagePatientCard` via `UEMRPatientUIController`, enabling shared widget-level behavior.
- [x] Treatment bed screen uses `UEMRPatientFolderWidget` via `UEMRPatientUIController`, enabling shared widget-level behavior.
- [x] `FEMRPatientUIData` consumers are limited to `UEMRTriagePatientCard` and `UEMRPatientFolderWidget` in current C++ code (search-validated).
- [x] `specs/README.md` is missing in this repository; using the established local spec structure from existing specs is acceptable.
- [ ] The reception detail widget blueprint can be updated to include the new checkbox control and bind it to the C++ widget field.
- [ ] Existing folder/card widget blueprints can display a good-looking `Not Registered` state without mandatory layout redesign (code fallback covers functionality).

## Rejected Approaches

### Approach: Store registration state in each exam/treatment machine actor separately
**Tried**: Considered adding per-machine booleans/caches in XRay/CT/Ultrasound/treatment-bed folder classes.  
**Failed because**: Duplicates state across multiple machine types, increases coupling, and does not scale to future exam machines.  
**Lesson**: Store the state on the patient and let shared UI paths consume it.

### Approach: Keep registration state only in reception UI/player controller local memory
**Tried**: Considered a local map keyed by patient pointer without replicating state on `AEMRPatient`.  
**Failed because**: Machine widgets on other clients and later interactions need a replicated, persistent source of truth; local UI/controller cache is not authoritative and is fragile across lifetime transitions.  
**Lesson**: Use a replicated patient-owned flag for cross-system consistency.

### Approach: Blank patient fields in `UEMRPatientUIController` and rely on `FEMRPatientUIData::IsValid()==false`
**Tried**: Considered forcing unregistered payloads to look invalid (empty name/age=0) so widgets early-return.  
**Failed because**: Current widgets log invalid-data warnings and would not render the required explicit `Not Registered` message; it conflates "no/invalid data" with "assigned but intentionally hidden".  
**Lesson**: Model unregistered as a first-class UI state with an explicit flag.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added a replicated patient flag on `AEMRPatient`, extended `Server_CompleteReceptionTask(...)` with a registration bool, set the flag on the server before routing, and updated the triage widget callsite with a placeholder bool.  
**Worked**: Rider targeted build succeeded for the touched files (`EMRPatient`, `EMRPlayerController`, `EMRTriagePatientDetailWidget`) with no signature/dependency issues.  
**Failed**: No runtime PIE/host-client validation was executed in architect pass.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Locked the authoritative design around a replicated patient-owned registration flag set at reception validation time (not machine-local state).

### Round 2
**Tested**: Temporary prototype added `FEMRPatientUIData` registration flag and unregistered rendering branches in `UEMRTriagePatientCard` and `UEMRPatientFolderWidget` (clear values + `Not Registered` fallback message), plus UI-controller payload assignment.  
**Worked**: Rider targeted build succeeded for the touched shared UI files (`EMRPatientUIData`, `EMRPatientUIController`, `EMRTriagePatientCard`, `EMRPatientFolderWidget`), confirming the shared-widget approach compiles without machine-specific changes.  
**Failed**: The prototype did not initially address `UEMRTriagePatientCard::InitializeCard()` calling `UpdateSeverityBorder()` after `HandleVitalStatsUpdated()`, which can reintroduce severity color for unregistered patients (runtime behavior leak by code-path review).  
**Wrong Assumptions**: Assuming a `HandleVitalStatsUpdated()` early branch alone was sufficient for the triage card was incorrect because `UpdateSeverityBorder()` is invoked immediately afterward in `InitializeCard()`.  
**Spec Changes**: Added an explicit requirement to gate or reorder `UpdateSeverityBorder()` so severity color remains hidden in the unregistered state.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes.
- `v0.2` - Added Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.2-note` - `specs/README.md` is missing in repository; format follows existing in-repo specs.
- `v0.3` - Architect Round 2 validated shared UI approach, added Prototype Validation Round 2, and closed triage-card severity-border leak risk in the spec.
