# Feature: Improve Labanalyzer

## Status: APPROVED

## Requirements

### Problem
The Lab Analyzer currently requires a separate interaction step (GA_interact) that locks the player before they can operate the machine, which makes basic actions feel gated and cumbersome.

### What the Player Can Do
- Any player can press Lab Analyzer buttons at any time, without first using GA_interact.
- The player can close/open the Lab Analyzer lid directly, without first entering an interaction mode.
- The player can start the test and select/deselect test buttons directly, without first using GA_interact.
- The player remains in normal control (not locked) while operating the Lab Analyzer controls.

### Acceptance Criteria
- A player can toggle the lid, select tests, and start the machine without first triggering GA_interact.
- Any player can press the machine buttons at any time (no “current operator” gating).
- Using GA_interact on the Lab Analyzer does not lock or restrict the player’s normal controls.
- The Lab Analyzer behaves the same as before for spinning/balance rules and test selection—only the interaction gating changes.

### Out of Scope
- Changes to lab test logic, balancing rules, tube spawning, or exam queue logic.
- New UI/UX beyond removing the interaction gating.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Implements lab analyzer state changes and currently gates actions by CurrentOperator.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Declares CurrentOperator and lab analyzer control methods.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.cpp` - GA_interact-triggered ability that starts/stops the lab analyzer exam.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Handles lab analyzer input mapping, active machine tracking, and button tracing.

### Existing Patterns
- Lab analyzer control input is only processed when the player has entered “exam” mode via GA_interact (Client_BeginLabAnalyzerExam + input mapping).
- Machine actions (lid, start, tests) are server-validated and currently require the player to be the CurrentOperator.

### Terminology
- “Lab Analyzer exam” = entering the machine-specific input mapping and setting ActiveLabAnalyzerMachine.
- “GA_interact” = gameplay ability triggered by the machine’s interactable event tag.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - allow lab analyzer button traces without ActiveLabAnalyzerMachine; resolve machine from hit component.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - remove CurrentOperator gating from lid/start/test handlers; track last start instigator for completion cue.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.cpp` - make GA_interact for lab analyzer a no-op (no input mapping lock).

### Data Structures
```cpp
// EMRPlayerCharacter.cpp (new helper in anonymous namespace or private method)
static AEMRLabAnalyzerMachine* ResolveLabAnalyzerFromHit(const UPrimitiveComponent* HitComponent)
{
    return HitComponent ? Cast<AEMRLabAnalyzerMachine>(HitComponent->GetOwner()) : nullptr;
}

// EMRLabAnalyzerMachine.cpp (existing methods updated; signatures unchanged)
void AEMRLabAnalyzerMachine::HandleStartButtonPressed(AEMRPlayerCharacter* Player);
void AEMRLabAnalyzerMachine::HandleLidTogglePressed(AEMRPlayerCharacter* Player);
void AEMRLabAnalyzerMachine::HandleTestButtonPressed(AEMRPlayerCharacter* Player, const FGameplayTag& TestTag);
```

### Implementation Steps
1. Update `AEMRPlayerCharacter::HandleAbilityInput` to attempt `TryHandleLabAnalyzerButtonSelect` whenever Confirm is pressed and the player is not in ultrasound/CT scan modes.
2. Update `AEMRPlayerCharacter::TryHandleLabAnalyzerButtonSelect` to:
   - Perform the existing trace.
   - For each hit component, resolve the owning `AEMRLabAnalyzerMachine` via `HitComponent->GetOwner()`.
   - Dispatch the existing server RPCs (start/lid/test) using the resolved machine.
3. Update `AEMRLabAnalyzerMachine` handlers to remove `CurrentOperator` equality checks so any player can press buttons.
4. When the start button is accepted (spin begins), set `CurrentOperator = Player` solely to preserve the completion cue.
5. After `HandleSpinCompleted` plays the completion cue, clear `CurrentOperator` to avoid stale references.
6. Update `UEMRGameplayAbility_LabAnalyzerMachine::ActivateAbility` to return early (log + EndAbility) without calling `TryStartExam`/`StopExam`.

### WorldEvents
- No new gameplay events. Existing server RPCs remain: `Server_HandleLabAnalyzerStartPressed`, `Server_HandleLabAnalyzerLidPressed`, `Server_HandleLabAnalyzerTestButtonPressed`.
- Replication continues via `bLidClosed`, `bIsSpinning`, `SelectedTests`.

### Critical Constraints
- Do not change lab test logic, tube balancing, or spin timing behavior.
- Do not lock or change player input mapping when interacting with the Lab Analyzer.
- Maintain server-authoritative state changes for lid, tests, and start.

### Edge Cases
- Multiple players pressing buttons simultaneously: server should accept the first valid start, ignore start while spinning or lid open.
- Hit trace returns non-lab analyzer components: ignore and fall through to world widget click.
- Completion cue should still play for the player who started the spin.

### Acceptance Criteria
- Any player can toggle the lid, select tests, and start the machine without GA_interact.
- GA_interact on the Lab Analyzer does not change input mapping or restrict movement.
- The machine still rejects start when spinning, lid open, or unbalanced.

---

## Assumptions
- [x] Lab analyzer button meshes are owned by `AEMRLabAnalyzerMachine` (so `HitComponent->GetOwner()` resolves the machine).
- [ ] The lab analyzer button meshes are hit by the same trace channel used for world widget interactions outside exam mode.
- [ ] GA_interact on Lab Analyzer has no downstream dependencies beyond starting/stopping the lab analyzer exam.

---

## Rejected Approaches

### Approach: Auto-enter exam mode on first button press
**Tried**: Considered reusing the existing exam input mapping but auto-activating it on first button press.  
**Failed because**: It still introduces a hidden “enter interaction mode” step and can lock player input.  
**Lesson**: The lab analyzer must be operable purely through standard gameplay input.

---

## Prototype Validation

### Round 1
**Tested**: Prototype change to resolve lab analyzer machine from hit component and remove CurrentOperator gating in button handlers.  
**Worked**: Code changes are localized to `EMRPlayerCharacter.cpp` and `EMRLabAnalyzerMachine.cpp`; no new dependencies needed.  
**Failed**: Not compiled or run; runtime behavior not verified.  
**Wrong Assumptions**: None identified in code review.  
**Spec Changes**: Added helper for machine resolution and clarified completion cue handling.

### Round 2
**Tested**: Prototype change to (1) ignore GA_interact in `EMRGameplayAbility_LabAnalyzerMachine`, and (2) set/clear `CurrentOperator` on start/completion for cue routing.  
**Worked**: Early-return in ability is straightforward; cue routing can be preserved without gating.  
**Failed**: Not compiled or run; runtime behavior not verified.  
**Wrong Assumptions**: None identified in code review.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation (round 1).

### v2
- Prototype validation round 2 (GA_interact no-op + cue routing).

---

## Blocker
