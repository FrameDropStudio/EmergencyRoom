# Feature: Improving Ultrasound Exam

## Status: APPROVED

## Requirements

### Problem
The ultrasound monitor currently shows a static texture, so players cannot see any motion during the exam.

### What the Player Can Do
- When starting an ultrasound exam on a patient, the monitor shows a looping ultrasound video (flipbook) instead of a static image.
- The flipbook is chosen randomly from a machine-level list and is not tied to pathology.
- If the exam is completed but the patient still has another pathology that requires ultrasound, the patient remains on the machine and the exam restarts from the beginning for the next pathology, using a new random flipbook.
- If the player cancels and restarts the exam for the same pathology, the flipbook stays the same.

### Acceptance Criteria
- On exam start, the monitor uses a flipbook chosen from the machine's list.
- The flipbook list is not tied to pathology.
- Canceling and restarting the exam for the same pathology keeps the same flipbook.
- Advancing to the next pathology on the same patient selects a new random flipbook.
- If no flipbooks are configured, the screen falls back to the default texture/material behavior.
- After completing the exam for one pathology, if another ultrasound-required pathology remains, the exam resets and begins again for that next pathology while keeping the patient on the machine.

### Out of Scope
- Creating or editing flipbook assets/materials in the editor.
- Adding new pathology tags.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- Source/LOD/Public/Interaction/EMRUltrasoundMachine.h - Ultrasound machine properties and screen material parameters.
- Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp - Exam flow, patient assignment, and UpdateScreenMaterial()/InitializeScreenMaterial() logic.
- Source/LOD/Public/Data/EMRUltrasoundTargetData.h - Existing pathology to socket mapping pattern for ultrasound.
- Source/LOD/Public/Subsystems/EMRSubsystemConfig.h - Stores data tables for pathology mappings.
- Source/LOD/Public/Characters/Patient/EMRPatientData.h - Patient data contains pathology tags used by the machine.

### Existing Patterns
- Ultrasound machine already updates a dynamic material instance on the monitor screen with scalar params each tick (UpdateScreenMaterial).
- Pathology-based selection exists for ultrasound target sockets via a data table.

### Terminology
- Pathology tags: EMR.Patient.Pathology.*
- Ultrasound targets from pathology data table in subsystem config

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - add flipbook list config, active flipbook state, replication, and helper declarations.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - select random flipbook, update monitor material, and loop exam across multiple ultrasound pathologies.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRUltrasoundMachine.h (new/updated fields)
UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Screen")
FName FlipbookTextureParamName = TEXT("UltrasoundFlipbook");

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Screen")
TObjectPtr<UTexture2D> DefaultUltrasoundScreenTexture = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Screen")
TArray<TObjectPtr<UTexture2D>> UltrasoundFlipbooks;

UPROPERTY(ReplicatedUsing = OnRep_ActiveFlipbook, VisibleAnywhere, Category = "EMR|Ultrasound|State")
TObjectPtr<UTexture2D> ActiveFlipbookTexture = nullptr;
```

### Implementation Steps
1. Add `FlipbookTextureParamName`, `DefaultUltrasoundScreenTexture`, and `UltrasoundFlipbooks` to `AEMRUltrasoundMachine` (all under parent category `EMR`).
2. Add `ActiveFlipbookTexture` replicated state and `OnRep_ActiveFlipbook()` to update the screen on clients.
3. Add a helper `SelectRandomFlipbook()` that chooses a random non-null texture from `UltrasoundFlipbooks` or returns `DefaultUltrasoundScreenTexture` if none are valid.
4. On exam start (`TryStartExam`), if `ActiveFlipbookTexture` is not set, select a random flipbook and store it.
5. Update `UpdateScreenMaterial()` to set the flipbook texture parameter:
   - If `ActiveFlipbookTexture` is valid, set it.
   - Else if `DefaultUltrasoundScreenTexture` is valid, set it (fallback).
6. Modify completion flow:
   - When sliders are solved, determine if other ultrasound pathologies remain after completing the current one.
   - If more remain, play completion cue (if any) and then reset the exam for the next pathology without releasing the patient or stopping the operator.
   - Only when no remaining pathologies exist should the ultrasound exam gameplay event be sent and the normal release/StopExam path run.
7. Add `ResetExamForNextPathology()` to reset probe/slider state, re-randomize slider targets, refresh target socket, pick a new random flipbook, and keep patient/operator in place.
8. On cancel/restart for the same pathology, do not clear `ActiveFlipbookTexture`.

### WorldEvents
- Final completion only: send gameplay event `EMR.Abilities.Exam.Ultrasound` once after the last ultrasound pathology is completed for the patient.

### Critical Constraints
- Do not introduce Paper2D or other new module dependencies; use `UTexture2D` assets.
- Flipbook selection must happen on the server and replicate to clients.
- If no flipbooks are configured, always fall back to the default texture and keep existing slider/target logic intact.

### Edge Cases
- No flipbooks configured -> fallback texture.
- Flipbook list exists but all textures are null -> fallback texture.
- Patient changes mid-exam -> reset flipbook to none (to be reselected on next start).
- Multiple ultrasound pathologies -> loop exam without releasing patient.

### Acceptance Criteria
- The machine picks a random flipbook from its list on exam start.
- The monitor uses a flipbook texture when configured; otherwise it uses the default texture.
- Each additional ultrasound-required pathology triggers a new exam cycle without releasing the patient.

---

## Assumptions
- [ ] `UltrasoundScreenMaterial` exposes a texture parameter matching `FlipbookTextureParamName`.
- [ ] The ultrasound machine BP will be configured with `UltrasoundFlipbooks` and `DefaultUltrasoundScreenTexture`.
- [ ] The exam queue should only be completed once per patient for ultrasound (after all ultrasound pathologies finish).

---

## Rejected Approaches
### Approach: Use Paper2D UPaperFlipbook assets
**Tried**: Considered using UPaperFlipbook directly.
**Failed because**: Would require enabling Paper2D and adding module dependencies, which is unnecessary for a material-driven flipbook.
**Lesson**: Prefer UTexture2D plus material flipbook params for this project.

### Approach: Store flipbooks on the ultrasound targets DataTable
**Tried**: Planned to store flipbook arrays on the ultrasound targets table rows.
**Failed because**: User requested a machine-level list not tied to pathology.
**Lesson**: Keep flipbook selection independent from pathology.

---

## User Feedback
- Switch to a machine-level list of flipbooks; no pathology linkage.

---

## Prototype Validation
### Round 1
**Tested**: Prototyped a flipbook selection helper in `EMRUltrasoundMachine.cpp` and confirmed the dynamic material update path can accept a texture parameter.
**Worked**: Flipbook selection from a `TArray<TObjectPtr<UTexture2D>>` is straightforward; the machine already uses a dynamic material instance on the screen mesh.
**Failed**: Completion must still be gated to the final pathology to avoid early exam queue completion.
**Wrong Assumptions**: None.
**Spec Changes**: Kept completion gating and multi-pathology loop from earlier iterations.

### Round 2
**Tested**: Injected a temporary texture parameter set in `UpdateScreenMaterial()` using the flipbook parameter name.
**Worked**: The monitor MID accepts a texture parameter set alongside existing scalar parameters.
**Failed**: None.
**Wrong Assumptions**: None.
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v4
- Switched to machine-level flipbook list with no pathology linkage.

### v5
- Clarified flipbook persistence on cancel and re-randomization on next pathology.

### v6
- Added prototype validation for texture param update and finalized randomization rules.

---

## Blocker
