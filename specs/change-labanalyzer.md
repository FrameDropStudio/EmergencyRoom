# Feature: Change LabAnalyzer

## Status: DRAFT

## Requirements

### Problem
The Lab Analyzer currently makes the player manage per-test selection (colored tube decals + individual test buttons), which adds unnecessary steps for a machine flow that should be a single processing action.

### What the Player Can Do
- When a patient is assigned to the Lab Analyzer, a patient tube is created as usual.
- The player can take the patient tube and place it in the Lab Analyzer.
- The player must still respect machine operating conditions before starting:
  - The centrifuge must be balanced.
  - The lid must be closed.
- The player starts processing by pressing only the Start button.
- After processing finishes, the patient is considered completed for the Lab Analyzer immediately (no extra test-selection gating).
- The player can then remove the processed tube and throw it away in the Lab Analyzer trash.

### Acceptance Criteria
- No per-test interaction is required on the Lab Analyzer machine.
- No colored test decals are shown/used on Lab Analyzer tubes.
- No test-button selection is required or possible for the Lab Analyzer flow.
- Start still fails when machine rules are not met (for example unbalanced or lid open).
- A successful spin completion immediately advances the patient’s Lab Analyzer completion state.
- Processed patient tubes remain trashable after completion.
- Existing Lab Analyzer core loop remains intact: spawn tube -> insert tube -> close lid -> start -> complete -> remove/trash.

### Out of Scope
- Redesigning the broader patient exam/treatment system outside Lab Analyzer behavior.
- Changing non-LabAnalyzer machine interactions.
- Adding new UX/tutorial content beyond removing the old per-test flow.

### Open Questions (if any)
- None currently.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Main Lab Analyzer flow: spawn tube, lid/start handling, balancing checks, spin completion, and patient exam completion trigger.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Declares test-button structures/state (`TestButtons`, `SelectedTests`) and machine interaction API.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Tube state model for required/completed tests and test decal rendering/update logic.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - Tube replicated test fields and decal-related configuration APIs.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm-input tracing routes clicks to lid, start, and test buttons.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - `CompleteExamForPatient` and missing-required-exam logic that currently gates completion on exam tags.
- `Source/LOD/Public/GAS/EMRTags.h` - LabAnalyzer root and child test gameplay tags, plus completion tags.
- `Source/LOD/Public/Data/EMRLabAnalyzerTestData.h` - Data model used for per-test tube decal metadata.
- `Source/LOD/Private/Tests/EMRPatientFlowAllActionsTests.cpp` - Automation coverage for LabAnalyzer root queue/completion mapping assumptions.

### Existing Patterns
- Machine authority is server-side (`HasAuthority()` checks), with replicated state and client feedback via cues.
- Player confirm input does world traces and dispatches explicit server RPCs (start/lid/test).
- Tube interactions are lock-gated by machine state (`lid closed`, `spinning`, `operator present`).
- Patient progression is driven through `UEMRExamQueueSubsystem::CompleteExamForPatient(...)` using gameplay tags.
- LabAnalyzer currently treats child exam tags under `EMR.Abilities.Exam.LabAnalyzer.*` as detailed test steps.

### Terminology
- `Patient tube`: tube tied to a patient’s pending lab exam.
- `Balance tube`: non-patient tube used to satisfy centrifuge balance.
- `Operator`: seated player currently controlling a Lab Analyzer machine.
- `Selected tests`: machine-side chosen child lab tags for the current run.
- `Required/Completed tests`: tube-side tags used to determine whether exam completion can trigger.
- `LabAnalyzer root exam`: `EMR.Abilities.Exam.LabAnalyzer` (non-child umbrella exam).
