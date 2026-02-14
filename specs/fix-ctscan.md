# Feature: fix-ctscan

## Status: APPROVED

## Requirements

### Problem
The CT scan exam progression is currently tied to operator presence. If the operator leaves before completion, machine button progression resets even though the exam itself should remain tied to the patient/machine state.

### What the Player Can Do
- CT scan progression is owned by the machine/patient exam state, not by the current operator.
- If an operator leaves mid-exam (cancel, disconnect, crash, etc.):
  - The operator exits control mode.
  - The CT machine keeps the current exam/button progression for the assigned patient.
- Another operator can take over and continue from the exact same CT progression state.
- CT scan progression resets only when:
  - The exam is fully completed.
  - The assigned patient leaves/is removed from that CT exam flow.

### Acceptance Criteria
- CT progression does not reset when operator changes or leaves.
- Re-entering CT for the same assigned patient resumes with the same Start/Validate progression.
- CT progression resets on successful CT completion.
- CT progression resets when the assigned patient is cleared/leaves.
- CT state replication remains server-authoritative and consistent across clients.

### Out of Scope
- Changes to CT success/failure targeting logic.
- Changes to patient queue logic outside reset triggers.
- Visual redesign of CT buttons.
- Changes to other machine types.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - Exam/button progression logic and reset triggers (`TryStartExam`, `StopExam`, `ResetExamState`, `ResetButtonState`, `TryCompleteExam`).
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` - Replicated CT state fields for operator/patient/button progression.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Cancel path (`TryHandleCTScanCancelInput` -> `Server_RequestCTScanExit` -> `StopExam`).
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Patient lifecycle assignment/release transitions that should drive true reset events.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CTScanMachine.cpp` - CT ability toggles machine start/stop interaction with current operator.

### Existing Patterns
- Machine state is server-authoritative and replicated.
- Operator presence controls input ownership, but machine owns exam lifecycle.
- Patient assign/release transitions are the existing source of truth for machine lifecycle resets.

### Terminology
- `CurrentOperator`: active CT operator input owner.
- `CurrentPatient`: patient currently assigned to CT machine.
- `ResetButtonState`: button progression reset helper.
- `ResetExamState`: full machine exam reset helper.
- CT buttons: `Start` (index 0), `Validate` (index 1).

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp`
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` (no API shape change expected; behavior change only)
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` (validation only; no code change expected)

### Data Structures
```cpp
// Existing signatures retained (behavior-only change)
void AEMRCTScanMachine::TryStartExam(AEMRPlayerCharacter* Player);
void AEMRCTScanMachine::StopExam(AEMRPlayerCharacter* Player, bool bFromCancel);
void AEMRCTScanMachine::ResetExamState(bool bKeepOperator);
void AEMRCTScanMachine::ResetButtonState();
void AEMRCTScanMachine::TryCompleteExam();
```

```cpp
// Planned behavior adjustments in existing methods
// TryStartExam:
// - keep operator lock + input mapping setup
// - DO NOT call ResetButtonState() on operator entry
//
// Reset points for button state remain:
// - ResetExamState(...) -> patient lifecycle transitions
// - TryCompleteExam() -> exam completion
```

### Implementation Steps
1. In `AEMRCTScanMachine::TryStartExam`, remove the `ResetButtonState()` call so exam progression is not reinitialized when operator changes.
2. Keep `StopExam(..., bFromCancel=true)` as operator-control teardown only (unlock/mapping end/current operator clear), with no exam progression reset.
3. Preserve existing reset ownership:
   - `ResetExamState(...)` continues to reset button state for patient assignment/removal transitions.
   - `TryCompleteExam()` continues to reset button state on successful completion.
4. Add a short in-code comment near `TryStartExam` flow to document that CT exam state is machine/patient-owned and intentionally not reset on operator entry.
5. Validate call paths still satisfy server-authoritative behavior:
   - cancel path (`TryHandleCTScanCancelInput` -> `Server_RequestCTScanExit` -> `StopExam`)
   - re-entry path (CT ability -> `TryStartExam`)
   - patient lifecycle reset path (`CurrentPatient` transition -> `ResetExamState`)
   - completion path (`TryCompleteExam`).

### WorldEvents
- No new tags/events are introduced.
- Existing CT exam gameplay event dispatch remains unchanged:
  - `EMRTags::Abilities::Exam::CTScan` from `TryCompleteExam()`.
- No changes to queue/treatment subsystem event contracts.

### Critical Constraints
- All authoritative exam state mutations stay on server in `AEMRCTScanMachine`.
- Operator presence controls only input ownership, not exam progression state.
- Button progression reset is allowed only on:
  - successful completion,
  - patient assignment/removal lifecycle reset.
- Replicated button state fields remain the single source of truth for clients.

### Edge Cases
- Operator cancels before pressing any button: state remains default and re-entry remains default.
- Operator cancels after `Start`: re-entry must keep `Start` consumed and `Validate` availability unchanged.
- Operator disconnect/crash while in CT: state should remain machine-owned for reassignment/re-entry.
- Patient changes while an operator is/was present: `ResetExamState` still clears stale progression.
- Completion while operator pointer changes: existing `CachedOperatorController` fallback in `TryCompleteExam` remains intact.

### Acceptance Criteria
- Canceling CT operation does not reset button progression for current assigned patient.
- Re-entering CT for the same patient continues from current progression.
- Completion still resets CT button progression.
- Patient release/reassignment still resets CT button progression.
- No behavior regression in CT cancel RPC or CT button press RPC validation.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `TryStartExam()` is the only operator-entry path that currently forces button reset.
- [x] `StopExam(..., true)` does not call `ResetButtonState()` and is safe to keep as control-only teardown.
- [x] Existing reset-on-completion path is centralized in `TryCompleteExam()`.
- [x] Existing reset-on-patient-lifecycle path is centralized in `ResetExamState(...)` on `CurrentPatient` transitions.
- [ ] Player disconnect semantics will eventually clear/replace `CurrentOperator` without requiring additional watchdog logic in this feature.

## Rejected Approaches

### Approach: Store CT button progression on PlayerCharacter
**Tried**: Considered persisting CT progression in `AEMRPlayerCharacter` and restoring it on re-entry.
**Failed because**: Progression is machine/patient state, not player state; this violates ownership and breaks takeover scenarios.
**Lesson**: Keep CT exam progression authoritative on machine actor state.

### Approach: Reset on operator exit, then reconstruct from machine runtime fields on re-entry
**Tried**: Considered resetting as-is, then rebuilding progression heuristically when a new operator starts.
**Failed because**: Reconstruction adds fragile inference and risks desync with replicated runtime state.
**Lesson**: Preserve real machine state directly instead of reconstructing.

## Prototype Validation

### Round 1
**Tested**: Temporarily removed `ResetButtonState()` call from `AEMRCTScanMachine::TryStartExam()` and compiled target file.
**Worked**: Targeted Rider build succeeded for `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp`.
**Failed**: No runtime PIE validation performed in architect pass.
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Locked design to behavior-only change at CT operator entry point; no new replicated fields needed.

### Round 2
**Tested**: Re-ran prototype with the same `TryStartExam()` reset removal plus a documentation comment, and compiled CT machine + player character files.
**Worked**: Targeted Rider build succeeded for `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` and `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`.
**Failed**: Runtime multiplayer verification was not executed during architect pass.
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Confirmed no additional API/replication changes are required; implementation remains a single behavior fix in CT machine entry path.

## Changelog
- `v0.1` - Created DRAFT requirements/context notes.
- `v0.2` - Added technical spec, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.2-note` - `specs/README.md` is missing in repository; structure aligned with existing specs.
- `v0.3` - Added Prototype Validation Round 2 and finalized architect plan.
