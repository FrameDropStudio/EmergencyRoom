# Feature: Remove Outline From Patients

## Status: APPROVED

## Requirements

### Problem
Patients show outline and hover name UI as if they are directly interactable, but players should only interact via machines/treatments.

### What the Player Can Do
- The player can look at patients without any outline highlight or hover name widget.
- The player still interacts with patients indirectly through exam/treatment systems as before.

### Acceptance Criteria
- Looking at a patient never shows an outline highlight.
- Patient hover/name widget never appears when targeting or looking at a patient.
- Other interactable objects continue to highlight and show their hover name widgets as usual.
- Exam/treatment flows that rely on patients continue working unchanged.

### Out of Scope
- Changing how patients are selected by exams/treatments.
- Removing patients from treatment logic or queues.
- New UI/art changes beyond removing outline/hover name.

### Open Questions
- Confirm whether any existing abilities or flows still require patients to be treated as interactable targets (even indirectly). If yes, we must keep that targeting path but suppress outline/name UI only; if no, we can remove patient from the interactable system entirely.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRInteractableComponent.h` - Defines highlight API (custom depth) and hover widget behavior.
- `Source/LOD/Private/Interaction/EMRInteractableComponent.cpp` - Applies/clears custom depth outline for interactables.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Patient implements `IEMRInteractableInterface` and owns `UEMRInteractableComponent`.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Patient builds interaction event data and reports “interactable enabled”.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - On target change, applies highlight and shows name widget for interactables.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - Detects interactable targets in front of the player.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Uses interactable targeting and `IsInteractableEnabled()` gating.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCastTreatment.cpp` - Targets patients via ECC_Patient and `GetInteractionEventData()`.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOralTreatment.cpp` - Same patient targeting pattern for oral treatments.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseSplintTreatment.cpp` - Same patient targeting pattern for splint treatments.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseIntravenousMedication.cpp` - Patient interaction via gameplay events, not interactable targeting.

### Existing Patterns
- Interactable highlight is driven by `UEMRInteractableComponent::ApplyHighlight()`/`ClearHighlight()` when `EMRPlayerCharacter` target changes.

### Terminology
- “Interactable” = actor implementing `IEMRInteractableInterface` with `UEMRInteractableComponent`.
- “Outline” = custom depth highlight applied by `ApplyHighlight()`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - patient interactable interface implementation (behavior change only).
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - disable direct interactable eligibility for patients.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Patient/EMRPatient.h
virtual bool IsInteractableEnabled_Implementation() const override;
```

```cpp
// Source/LOD/Private/Characters/Patient/EMRPatient.cpp
bool AEMRPatient::IsInteractableEnabled_Implementation() const
{
    return false;
}
```

### Implementation Steps
1. Update `AEMRPatient::IsInteractableEnabled_Implementation()` to always return `false` so patients are excluded from the interactable targeting system.
2. Keep `UEMRInteractableComponent` on patients to preserve `GetInteractionEventData()` usage for treatment abilities.
3. Validate no other systems rely on interactable detection for patients (see Assumptions).

### WorldEvents
- No new WorldEvents. Existing gameplay events remain unchanged.

### Critical Constraints
- Do not remove `IEMRInteractableInterface` from `AEMRPatient` (treatment abilities depend on `GetInteractionEventData()`).
- Do not change treatment ability targeting (ECC_Patient traces must continue to work).

### Edge Cases
- If any non‑treatment flow currently expects patients to be selectable via interactable targeting, it will no longer trigger; confirm none exist.

### Acceptance Criteria
- Patients never receive outline highlight or hover name widget during interactable targeting.
- Other interactable objects still highlight and show name widgets as before.
- Treatment/exam flows involving patients remain functional.

---

## Assumptions
- [x] Treatment abilities target patients via ECC_Patient line traces and do not rely on `IsInteractableEnabled()` or interactable targeting (validated by code inspection in treatment abilities).
- [ ] No other gameplay flow requires patients to be targetable via `UEMRInteractableDetectionComponent`/`EMRGameplayAbility_Interact`.
- [ ] Patient hover/name widget is only shown by `AEMRPlayerCharacter::HandleInteractableTargetChanged`.

---

## Rejected Approaches

### Approach: Add highlight/name suppression flags to `UEMRInteractableComponent`
**Tried**: Considered adding per‑actor flags to disable highlight/name widgets while keeping interactable targeting.  
**Failed because**: Would still allow patients to become the active interactable target and potentially block machine interaction; also adds new API surface.  
**Lesson**: If patients should not be directly interactable, exclude them from interactable targeting entirely.

### Approach: Skip highlight/name in `AEMRPlayerCharacter` when target is a patient
**Tried**: Considered short‑circuiting `HandleInteractableTargetChanged()` for `AEMRPatient`.  
**Failed because**: Patients would still be selected as the current interactable target and could block interaction with machines; still “directly interactable” from the targeting system’s perspective.  
**Lesson**: The targeting filter (`IsInteractableEnabled`) is the correct gate, not just UI suppression.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily set `AEMRPatient::IsInteractableEnabled_Implementation()` to always return `false`.  
**Worked**: The change is localized and does not require interface removal or treatment ability updates.  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Chose “exclude patients from interactable targeting” as the primary mechanism to remove outline/name widget.

### Round 2
**Tested**: Re‑applied the same prototype change and verified interactable targeting and treatment abilities rely on different detection paths by code inspection.  
**Worked**: Confirms patients can be excluded from interactable targeting without touching treatment ability targeting.  
**Failed**: No runtime validation performed.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Clarified affected files and rejected UI‑only suppression.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation (Round 1)

### v2
- Added additional context files, rejected UI-only suppression approach, and Prototype Validation (Round 2)

---

## Blocker
