# Feature: fix-exam-flow

## Status: APPROVED

## Requirements

### Problem
Players can assign non-required exams, but those optional exams cannot be started at the exam machines. This breaks the intended “waste time but allowed” flow.

### What the Player Can Do
- At reception, assign any exam (required or optional) to a patient.
- Start and complete any assigned exam at its corresponding machine, even if it is not required by pathology.
- Continue the full exam flow (queue → machine → completion) for all exam types in the game.

### Acceptance Criteria
- Any assigned exam (required or optional) can be started at its machine without being blocked.
- This works for all exam types in the game, not just current machine exams.
- Optional exams do not affect progression: the patient goes to treatment only when all required exams are completed.
- Optional exams do not break existing flows: waiting in queue, under exam, leaving, and treatment transitions still behave correctly.

### Out of Scope
- Changing which exams are required for a pathology.
- Adding new exam types or new machines.
- UI/UX redesign.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientDetailWidget.cpp` - Collects selected exam tags and calls `Server_CompleteReceptionTask`.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - `Server_CompleteReceptionTask` sends exams into the exam queue subsystem.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - Exam queue API, mapping helpers, and required exam checks.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Queue creation, machine mapping, assignment, and exam completion flow.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Machines subscribe to queue events and assign patients via `GetNextPatientForMachine`.
- `Source/LOD/Public/GAS/EMRTags.h` - Exam tag definitions used in selection and queue logic.
- `Source/LOD/Public/Data/EMRExamQueueMapping.h` - Data mapping of exam tags to machine tags/queue tags.
- `Source/LOD/Public/Data/EMRExamRequirementsForPathologyMapping.h` - Pathology → required exams mapping.

### Existing Patterns
- Reception selection → `Server_CompleteReceptionTask` → `UEMRExamQueueSubsystem::AddPatientToExamQueue`.
- Machines receive `OnPatientAddedToExamQueue` and call `GetNextPatientForMachine` for assignment.
- Treatment transition is gated by required exam completion in `DoesPatientSatisfyRequiredExams`.

### Terminology
- “Exam queue” = per-exam patient queues managed by `UEMRExamQueueSubsystem`.
- “MachineTypeTag” = gameplay tag representing a machine category used for queue/machine routing.

---

## User Feedback
- After completing a non-required exam (e.g., Ultrasound) when other exams remain, the patient stays at the ultrasound exit point and does not move to the next exam queue area.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Allow optional XRay exams by falling back to any available target sockets when no pathology match exists.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - Allow optional CTScan exams by selecting fallback sockets when the patient has no matching pathology rows.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Allow optional ultrasound exams by populating fallback pathologies/targets when none match the patient.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Ensure optional lab exams produce test tags and spawn tubes even when no required tests exist.
- `Content/EmergencyRoom/Gameplay/Machine/DT_ExamQueueMapping.uasset` - Verify every exam tag in the game has a queue/machine mapping row.
- `Content/EmergencyRoom/Gameplay/Machine/XRay/DT_XRayTargetData.uasset` - Ensure at least one row exists for fallback target selection.
- `Content/EmergencyRoom/Gameplay/Machine/Ultrasound/DT_UltrasoundTargetData.uasset` - Ensure at least one row exists for fallback target selection.
- `Content/EmergencyRoom/Gameplay/Machine/CTScan/DT_CTScanTargetData.uasset` - Ensure at least one row exists for fallback target selection.

### Data Structures
```cpp
// Source/LOD/Private/Interaction/EMRXRayMachine.cpp
namespace
{
    static bool AppendFallbackXRaySocketsFromRow(const TArray<FEMRXRayTargetData*>& Rows, TSet<FName>& OutSockets);
}

// Source/LOD/Private/Interaction/EMRCTScanMachine.cpp
namespace
{
    static void AppendAllCTScanSockets(const TArray<FEMRCTScanTargetData*>& Rows, USkeletalMeshComponent* PatientMesh, TArray<FName>& OutSockets);
}

// Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp
namespace
{
    static bool AppendFallbackUltrasoundPathologyFromRow(const TArray<FEMRUltrasoundTargetData*>& Rows, TSet<FGameplayTag>& OutPathologies);
}

// Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp
namespace
{
    static bool AddFallbackLabTest(const TArray<FEMRLabAnalyzerTestButtonDef>& Buttons, FGameplayTagContainer& OutTests);
}
```

### Implementation Steps
1. **XRay fallback targets**
   - In `AEMRXRayMachine::RefreshRequiredSockets`, after collecting sockets for patient pathologies, detect when no sockets were found.
   - If empty, call `AppendFallbackXRaySocketsFromRow(...)` to gather socket names from a single random row in `DT_XRayTargetData`, then filter by the patient mesh.
   - Log a warning when fallback targets are used (optional exam case).
2. **CTScan fallback target socket**
   - In `AEMRCTScanMachine::RefreshTargetSocket`, if no sockets were found for patient pathologies, call `AppendAllCTScanSockets(...)` to collect sockets from all rows.
   - Select a random valid socket; keep behavior unchanged if no sockets exist at all.
3. **Ultrasound fallback pathology selection**
   - In `AEMRUltrasoundMachine::BuildRemainingUltrasoundPathologies`, if no pathology matches were found, call `AppendFallbackUltrasoundPathologyFromRow(...)` to seed a single fallback pathology from the table.
   - Keep `SelectActivePathology` and `RefreshTargetSocketForActivePathology` unchanged aside from using the populated fallback list.
4. **Lab analyzer optional tests**
   - In `AEMRLabAnalyzerMachine::GetLabTestsForPatient`, if the exam tag is a specific lab test (root matches but not exact root), always include it in the result (even if required tests exist).
   - If the exam tag is `LabAnalyzer.Root` and no required tests are missing, call `AddFallbackLabTest(...)` to choose one valid test from `TestButtons`.
   - Ensure the tube spawns with at least one test tag so the exam can complete.
5. **Data validation**
   - In editor, open `DT_ExamQueueMapping` and confirm every exam tag the reception UI can assign has a row with `ExamTag`, `MachineTypeTag`, and `QueueTag`.
   - Ensure each target data table has at least one row so fallback selection can always produce a target.

### WorldEvents
- No new WorldEvents. Existing exam completion flow continues to use gameplay events and `UEMRExamQueueSubsystem::CompleteExamForPatient`.

### Critical Constraints
- Do not change `UEMRExamQueueSubsystem::DoesPatientSatisfyRequiredExams` logic; treatment gating remains tied to required exams only.
- All fallback target selection must run on the server (authoritative machine logic).
- Optional exams must still complete through the existing gameplay event path for their exam tag.

### Edge Cases
- If a target data table is missing or empty, the exam still cannot start; log a warning and keep current behavior.
- If a patient mesh lacks all sockets referenced by fallback rows, the exam remains blocked for that machine (log for debugging).
- Lab analyzer: if `TestButtons` has no valid test tags, optional lab exams will still not spawn tubes (log).

### Acceptance Criteria
- Optional exams for XRay/CTScan/Ultrasound start even when the patient has no matching pathology target data.
- Optional lab analyzer exams spawn a tube with at least one test tag and can be completed.
- Patients only advance to treatment once required exams are completed; optional exam completion does not override this.
- Existing queue/phase transitions (waiting in queue, under exam, leaving) still behave as before.

---

## Assumptions
- [ ] `DT_ExamQueueMapping` contains rows for every exam tag the reception UI can assign (including optional ones).
- [x] XRay/CTScan/Ultrasound machines can access their target data tables at runtime and use their rows for fallback selection.
- [x] Lab analyzer `TestButtons` contain valid lab test tags that can be used for fallback.

---

## Rejected Approaches

### Approach: Skip target selection and auto-complete optional exams
**Tried**: Considered completing exams immediately when no pathology data exists.  
**Failed because**: It removes the “lose time” gameplay and bypasses the machine interaction loop.  
**Lesson**: Optional exams still need a real interaction target or test list to preserve gameplay pacing.

---

## Prototype Validation

### Round 1
**Tested**: Temporary fallback target selection in XRay/CTScan/Ultrasound and fallback lab test selection in Lab Analyzer.  
**Worked**: The machines already have access to their data tables and can select fallback rows without new replication or data flow.  
**Failed**: No runtime test run; behavior depends on data table contents and patient mesh sockets.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added explicit fallback selection steps and data table validation requirements.

### Round 2
**Tested**: Adjusted fallback to use a single random row for XRay/Ultrasound to avoid multi-pathology overload.  
**Worked**: Single-row fallback is feasible within existing selection logic.  
**Failed**: No runtime validation; relies on row data quality and mesh sockets.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Refined fallback behavior to select only one pathology/row per optional exam.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, fallback target selection, and lab analyzer optional test handling.

### v2
- Refined fallback selection to single-row targets for XRay/Ultrasound.

---

## Blocker
