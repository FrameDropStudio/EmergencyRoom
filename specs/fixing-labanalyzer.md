# Feature: Fixing LabAnalyzer

## Status: APPROVED

## Requirements

### Problem
Patients who only have the LabAnalyzer exam remaining after finishing another exam are teleporting to their treatment bed instead of walking. Also, when a player inserts a tube into the LabAnalyzer machine, the tube does not stay in the slot and falls through.

### What the Player Can Do
- When a patient finishes an exam and only LabAnalyzer remains, the patient is assigned to a treatment bed and walks to it like any other bed-assigned patient.
- If no treatment bed is available, the patient waits in the exam queue area.
- When a player inserts a tube into the LabAnalyzer machine, the tube snaps to the TubeSlot and remains locked in place (no physics), while still moving with the rotating motor mesh.

### Acceptance Criteria
- Patients with only LabAnalyzer remaining are assigned a treatment bed and walk to it (no teleport) after finishing another exam.
- If no bed is available, the patient remains waiting in the exam queue area for LabAnalyzer.
- Inserted tubes snap to the TubeSlot’s location and rotation and remain locked in place.
- Inserted tubes move correctly with the motor mesh rotation (centrifuge rotor).
- Tube insertion remains stable for server + clients.

### Out of Scope
- New LabAnalyzer UI, new tests, or changes to LabAnalyzer gameplay flow.
- Changes to patient exam scheduling rules beyond the LabAnalyzer-only transition.
- Visual/animation polish beyond fixing teleport and tube placement.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Handles exam queue completion and transitions to treatment; contains the LabAnalyzer-only branch after finishing an exam.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Implements tube insertion and slot attachment (`TryInsertTube`, `AssignTubeToSlot`), likely where snapping/locking needs adjustment.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Tube behavior/state replication and carryable interactions.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` - Ability that routes “use tube” events to the machine insertion logic.
- `Source/LOD/Private/Behavior/Tasks/EMRBTTask_SnapToTarget.cpp` - Teleport-style snap task used by patient AI when aligning to targets.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Physics/collision toggling for carryable items (tube locking).

### Existing Patterns
- Exam completion transitions are driven from `CompleteExamForPatient` in the exam queue subsystem.
- Tube insertion uses `AttachToComponent` with `SnapToTargetNotIncludingScale`, plus a carryable `DropAtLocation` call before attachment.

### Terminology
- “LabAnalyzer” exam is tagged under `EMR.Abilities.Exam.LabAnalyzer.*`
- “LabAnalyzer-only” logic appears in the exam queue subsystem when checking missing exams.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Behavior/Tasks/EMRBTTask_SnapToTarget.h` - add max snap distance to prevent long-range teleports.
- `Source/LOD/Private/Behavior/Tasks/EMRBTTask_SnapToTarget.cpp` - enforce max snap distance before teleporting.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - add lock-in-place API for non-carried attachments.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - implement lock-in-place physics/collision behavior.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - replicate inserted state and apply lock-in-place.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - update replication + insertion state handling.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - rely on tube insertion state to lock physics when snapping to slot.

### Data Structures
```cpp
// EMRCarryableComponent.h
UFUNCTION(BlueprintCallable, Category = "EMR|Carry")
void SetLockedInPlace(bool bLocked);

// EMRCarryableComponent.h (private)
bool bLockedInPlace = false;

// EMRLabAnalyzerTube.h
UPROPERTY(ReplicatedUsing = OnRep_TubeState, BlueprintReadOnly, Category = "EMR|LabAnalyzer")
bool bInsertedInMachine = false;

// EMRBTTask_SnapToTarget.h
UPROPERTY(EditAnywhere, Category = "EMR", meta = (ClampMin = "0.0"))
float MaxSnapDistance = 200.0f;
```

### Implementation Steps
1. Add `SetLockedInPlace` to `UEMRCarryableComponent` and incorporate `bLockedInPlace` into physics + collision handling.
2. Replicate `bInsertedInMachine` on `AEMRLabAnalyzerTube` and apply carryable lock in `SetInsertedInMachine` + `OnRep_TubeState`.
3. Ensure `AEMRLabAnalyzerMachine::AssignTubeToSlot` uses `SetInsertedInMachine` (already called) so physics locking is applied when tubes snap to slots.
4. Add `MaxSnapDistance` to `UEMRBTTask_SnapToTarget` and early-fail snapping when the patient is far from the target to avoid long-range teleports.
5. Verify lab-only flow: bed assignment still uses `TryAssignPatientToBedForExam`, and with snap-distance gating patients should walk instead of teleporting.

### WorldEvents
- No new gameplay tags or message channels are introduced. Movement continues to use existing `EMR.GMS.AI.Navigation.MoveToBed` intent broadcast by the treatment subsystem.

### Critical Constraints
- All gameplay-authoritative state changes remain server-only.
- Inserted tubes must be non-physical (no gravity, no collision) and remain attached to tube slots, following rotor movement.
- If no bed is available for lab-only remaining exams, patients stay in the exam queue area.

### Edge Cases
- Tube slot anchors missing or empty: insertion should fail and log; tube remains carryable.
- Tube removed while spinning or lid closed: interaction locks remain authoritative (existing behavior).
- MaxSnapDistance set to 0: snapping behavior remains unchanged (teleport allowed).
- Clients must see tube locked in place and rotating with the rotor when inserted.

### Acceptance Criteria
- Patients with only LabAnalyzer remaining walk to assigned beds; no long-distance teleports.
- If no bed is available, patients remain waiting in the exam queue area.
- Inserted tubes snap to the tube slot and remain locked in place.
- Inserted tubes move with the rotor mesh.
- Behavior is stable across server + clients.

---

## Assumptions
- [ ] Tube slot anchor components in the LabAnalyzer blueprint are attached to the rotor mesh so attachment inherits rotation.
- [ ] `UEMRBTTask_SnapToTarget` failing when far allows the behavior tree to keep normal movement (no teleport).
- [ ] Disabling physics/collision via `SetLockedInPlace` is sufficient; no additional attachment replication changes required.

---

## Rejected Approaches

### Approach: Remove DropAtLocation before attaching tube
**Tried**: Considered skipping `DropAtLocation` to avoid re-enabling physics.  
**Failed because**: It is used by carryable flow to detach cleanly and update replication state; removing it risks regression for other carryables.  
**Lesson**: Use a dedicated lock-in-place state instead of altering general carryable drop behavior.

### Approach: Disable physics via direct StaticMesh access in LabAnalyzerMachine
**Tried**: Prototype a `GetStaticMeshComponent()` accessor on `AEMRItemActor` and disable physics directly in `AssignTubeToSlot`.  
**Failed because**: Increases coupling between machine logic and item internals, and bypasses carryable component state rules.  
**Lesson**: Keep physics control centralized in the carryable component.

---

## Prototype Validation

### Round 1
**Tested**: Added `SetLockedInPlace` to carryable, replicated `bInsertedInMachine` on tube, and added `MaxSnapDistance` guard in snap task.  
**Worked**: Code paths are consistent with existing carryable + tube insertion flow; attachment remains authoritative on server.  
**Failed**: Not validated in runtime due to missing UE build/run in this environment.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Added carryable lock-in-place API and snap-distance guard to avoid teleporting.

### Round 2
**Tested**: Directly disabling tube physics via a public static-mesh getter on `AEMRItemActor`.  
**Worked**: Technically feasible in code, but introduces tight coupling.  
**Failed**: Rejected as an architectural regression for carryable items.  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Documented the approach as rejected; retained carryable lock-in-place plan.

---

## Changelog

### v0
- Initial draft
- Added Technical Specs, assumptions, and prototype notes

### v1
- Added second prototype validation and rejected direct mesh access

---

## Blocker
