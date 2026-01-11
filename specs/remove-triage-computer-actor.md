# Feature: Remove triage computer actor

## Status: APPROVED

## Requirements

### Problem
The TriageComputer Actor and its supporting systems are now redundant because the global world-widget click system replaces the old triage interaction flow. Keeping the actor and its logic adds maintenance cost.

### What the Player Can Do
- The player can still use triage UI widgets as before (no changes to triage widgets themselves).
- Any triage functionality that exists outside the TriageComputer Actor remains intact.
- No player-facing change other than the removal of the TriageComputer Actor flow.

### Acceptance Criteria
- All code and assets related to the TriageComputer Actor and its interaction flow are removed.
- The triage computer ability is removed.
- Any gameplay tags/events specific to triage computer interaction are removed.
- Triage UI widgets are not modified or deleted.
- Gameplay remains stable (no broken references) after removing the actor and its support code.

### Out of Scope
- Editing or redesigning any triage UI widgets.
- Changing the global world-widget click system.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRTriageComputerActor.h` - triage computer actor API and replicated seat state.
- `Source/LOD/Private/Interaction/EMRTriageComputerActor.cpp` - triage computer actor implementation (widget component, seating, run phase gating).
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_TriageComputerInteract.h` - triage computer ability definition.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageComputerInteract.cpp` - triage computer ability flow and input handling.
- `Source/LOD/Public/GAS/EMRTags.h` / `Source/LOD/Private/GAS/EMRTags.cpp` - `TriageComputerInteract` tag declaration/definition.
- `Content/EmergencyRoom/` - triage computer actor blueprints and level placements (must be removed).

### Existing Patterns
- Triage computer uses `UWidgetComponent` in world space and an interactable component with a gameplay event tag.
- The triage ability swaps input to `Confirm` and uses `TryHandleHoveredWidgetInteract` on the player character.

### Terminology
- Triage computer
- Triage computer interact tag
- Triage computer ability

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRTriageComputerActor.h` - delete (triage computer actor class).
- `Source/LOD/Private/Interaction/EMRTriageComputerActor.cpp` - delete.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_TriageComputerInteract.h` - delete.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageComputerInteract.cpp` - delete.
- `Source/LOD/Public/GAS/EMRTags.h` - remove `EMRTags::Abilities::TriageComputerInteract`.
- `Source/LOD/Private/GAS/EMRTags.cpp` - remove `TriageComputerInteract` definition.
- `Content/EmergencyRoom/**/` - remove triage computer actor blueprints and any placements in maps (levels/blueprints referencing the actor).

### Data Structures
```cpp
// Remove triage computer specific types:
// - AEMRTriageComputerActor (header/cpp)
// - UEMRGameplayAbility_TriageComputerInteract (header/cpp)
// - EMRTags::Abilities::TriageComputerInteract
```

### Implementation Steps
1. Remove the triage computer gameplay tag:
   - Delete declaration/definition of `EMRTags::Abilities::TriageComputerInteract`.
2. Remove the triage computer ability:
   - Delete `UEMRGameplayAbility_TriageComputerInteract` header and cpp files.
3. Remove the triage computer actor class:
   - Delete `AEMRTriageComputerActor` header and cpp files.
4. Update assets:
   - Remove any triage computer blueprints that subclass `AEMRTriageComputerActor`.
   - Remove triage computer actor placements from maps/levels.
   - Ensure no data assets or configs reference the removed ability/tag.
5. Keep triage UI widgets intact:
   - Do not modify any triage UI widget assets/classes.

### WorldEvents
- None. Removal only.

### Critical Constraints
- Do not modify or delete triage UI widgets.
- Remove triage computer ability, tag, actor, and any asset references.
- Project must load without missing class/tag references.

### Edge Cases
- Map or blueprint still references the removed actor class → must be cleaned to avoid load errors.
- Ability grants in player/ability data assets still reference the removed triage ability → must be removed.

### Acceptance Criteria
- All code and assets related to the TriageComputer Actor and its interaction flow are removed.
- The triage computer ability is removed.
- Any gameplay tags/events specific to triage computer interaction are removed.
- Triage UI widgets are not modified or deleted.
- Gameplay remains stable (no broken references) after removing the actor and its support code.

---

## Assumptions

- [ ] No other systems depend on `EMRTags::Abilities::TriageComputerInteract`.
- [ ] Triage computer ability is granted via a BP/asset that can be safely updated.
- [ ] Triage computer actor is only used in content assets that can be removed or edited.

---

## Rejected Approaches

### Approach: Keep the triage computer actor but disable interaction
**Tried**: Leaving the actor in place while disabling its interaction tag/ability.
**Failed because**: The requirement is to remove everything related to the triage computer actor, not just disable it.
**Lesson**: Remove actor classes and asset references entirely.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily removed `TriageComputerInteract` tag declaration/definition and searched for remaining references to the tag/ability/actor.
**Worked**: No additional code references remained beyond the triage computer actor/ability/tag files identified.
**Failed**: Full runtime validation not performed; content references still need manual removal.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Added explicit asset cleanup steps and acceptance criteria to avoid missing class references.

### Round 2
**Tested**: Re-checked codebase references for `TriageComputerInteract` and `AEMRTriageComputerActor` after spec updates to confirm removal scope is complete.
**Worked**: All remaining references are confined to the triage computer actor/ability/tag files and content assets.
**Failed**: No runtime validation.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation for removing triage computer actor.

### v2
- Added second prototype validation pass (scope confirmation).

---

## Blocker
