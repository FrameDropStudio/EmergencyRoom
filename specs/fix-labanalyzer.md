# Feature: Fix LabAnalyzer

## Status: APPROVED

## Requirements

### Problem
When a player tries to trash a lab analyzer tube, the interaction sometimes turns into a “place tube on trash” action instead of trashing, causing unreliable gameplay.

### What the Player Can Do
- When seated as the lab analyzer operator, carrying a lab analyzer tube, and aiming at the lab analyzer trash, the player can reliably trash the tube using the interact/confirm action.
- The trash interaction takes priority over placing the tube on the trash.

### Acceptance Criteria
- With a tube carried, while seated as the lab analyzer operator, and the lab analyzer trash in interaction range/aim, confirm interaction consistently triggers the trash action (tube is removed).
- If the tube cannot be trashed, the trash is not interactable (no interaction) and the tube is not placed on the trash.
- Normal placement behavior still works when the player is not aiming at the trash, or the trash is not a valid target.

### Out of Scope
- Changes to lab analyzer test logic, tube contents, or machine exam flow.
- General changes to the item placement system outside of the lab analyzer trash interaction.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTrash.h` - Lab analyzer trash actor implementing interactable interface.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTrash.cpp` - Trash collision + display name setup.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - `Server_HandleConfirmInteraction` chooses “use” vs “place” and uses `FindBestUsableTargetHit`.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` - Handles tube use on machine or trash; requires lab analyzer operator and checks trash eligibility.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - `CanBeTrashed` and tube state used to gate trashing.
- `Source/LOD/Public/Interaction/EMRItemPlacementComponent.h` - Placement query API used to detect trash hits.
- `Source/LOD/Private/Interaction/EMRItemPlacementComponent.cpp` - Placement trace uses `ECC_Visibility` line trace, which can hit the trash mesh.

### Existing Patterns
- Interaction with carried items prioritizes “use” via `FindBestUsableTargetHit`; if no usable target, it sends a “place” event.
- Lab analyzer tube use is implemented through a gameplay ability triggered by `EMRTags::Event::LabAnalyzer::UseTube`.

### Terminology
- “Lab Analyzer tube” = `AEMRLabAnalyzerTube`
- “Lab Analyzer trash” = `AEMRLabAnalyzerTrash`

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - add lab tube/trash gating and fallback use targeting.

### Data Structures
```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
// File-scope helper (anonymous namespace)
static bool IsLabAnalyzerOperator(const AEMRPlayerCharacter* Player, AEMRLabAnalyzerMachine*& OutMachine);
```

### Implementation Steps
1. Add a file-scope helper in `AEMRPlayerCharacter.cpp` to determine whether the player is the current lab analyzer operator by iterating `AEMRLabAnalyzerMachine` actors and comparing `GetCurrentOperator()`.
2. In `AEMRPlayerCharacter::Server_HandleConfirmInteraction`, when `FindBestUsableTargetHit` succeeds, if the carried actor is an `AEMRLabAnalyzerTube` and the target actor is `AEMRLabAnalyzerTrash`, gate the use event:
   - If the player is not the current lab analyzer operator, return without sending any event.
   - If `Tube->CanBeTrashed()` is false, return without sending any event.
3. After `FindBestUsableTargetHit` fails, query placement once (existing `ItemPlacementComponent->QueryPlacement`) and cache the `FEMRItemPlacementResult`.
4. If the carried actor is an `AEMRLabAnalyzerTube` and the placement hit actor is `AEMRLabAnalyzerTrash`:
   - If the player is not the current lab analyzer operator, return without sending any event.
   - If `Tube->CanBeTrashed()` is false, return without sending any event.
   - Otherwise, build a **use** event via `UEMRCarryableComponent::BuildUseObjectEventData` with the trash as target, attach `TargetData` from the placement hit, send the gameplay event, and return.
5. For all other cases, keep the existing place-event flow. Reuse the cached placement hit to set `PlaceEvent.TargetData` when available.
6. Add `#include "Interaction/EMRLabAnalyzerTrash.h"` to `EMRPlayerCharacter.cpp` for the trash cast.

### WorldEvents
- **Use Lab Analyzer Tube** (`EMRTags::Event::LabAnalyzer::UseTube` via `BuildUseObjectEventData`): sent when aiming at trash with a valid tube while seated; ability destroys the tube on the server.
- **Place Carried Object** (carryable `PlaceObjectEventTag`): suppressed when the hit actor is `AEMRLabAnalyzerTrash` and the carried actor is a lab tube; otherwise unchanged.

### Critical Constraints
- Trashing a lab analyzer tube is allowed only when the player is the current lab analyzer operator (server-side check).
- Never place a lab analyzer tube on the lab analyzer trash; if trash is the hit surface and the tube cannot be trashed, do nothing.
- Do not alter placement behavior for non-lab items.

### Edge Cases
- If placement tracing does not hit the trash mesh, the interaction falls back to the existing placement behavior.
- If the tube is a balance tube or has incomplete tests (`CanBeTrashed == false`), the confirm interaction does nothing when aimed at trash.
- If multiple lab analyzer machines exist, operator detection must still select the one whose `CurrentOperator` is this player.

### Acceptance Criteria
- With a tube carried, while seated as the lab analyzer operator, and aiming at the lab analyzer trash, confirm interaction always triggers the trash action.
- If the tube cannot be trashed, confirm interaction aimed at the trash does nothing (no trash, no placement).
- Normal placement behavior remains unchanged for other targets and non-lab items.

---

## Assumptions
- [x] `AEMRPlayerCharacter` always has an `ItemPlacementComponent` (created in constructor).
- [ ] The placement line trace reliably hits `AEMRLabAnalyzerTrash` when the player is aiming at it, even if the sphere sweep in `FindBestUsableTargetHit` misses.

---

## Rejected Approaches
### Approach: Drive `AEMRLabAnalyzerTrash::IsInteractableEnabled` off the carried tube
**Tried**: Considered making the trash non-interactable when the tube cannot be trashed.  
**Failed because**: The interface does not receive the interactor or carried item, so it cannot reliably reflect per-player tube state.  
**Lesson**: Per-item gating belongs in the player interaction flow, not the trash actor.

### Approach: Globally ignore the trash in item placement traces
**Tried**: Considered excluding `AEMRLabAnalyzerTrash` from placement traces.  
**Failed because**: This would affect all items and placements, not just lab tubes, and introduces hidden global behavior.  
**Lesson**: The suppression should be scoped to lab analyzer tube interactions only.

---

## Prototype Validation
### Round 1
**Tested**: Prototyped server-side fallback in `Server_HandleConfirmInteraction` to detect trash from placement hits, plus operator gating and `CanBeTrashed()` checks before sending the use event.  
**Worked**: Logic fit within existing interaction flow and does not require new assets or replicated state.  
**Failed**: No runtime validation performed here (no compile or in-editor test).  
**Wrong Assumptions**: None found during prototype.  
**Spec Changes**: Added placement-hit fallback and explicit “no interaction” path when trashing is not allowed.

### Round 2
**Tested**: Added gating when `FindBestUsableTargetHit` directly targets the trash, ensuring operator and `CanBeTrashed()` checks apply before sending a use event.  
**Worked**: Gate fits cleanly in the existing use-target branch and aligns with trash-only interaction constraints.  
**Failed**: No runtime validation performed here (no compile or in-editor test).  
**Wrong Assumptions**: None found during prototype.  
**Spec Changes**: Explicitly gate trash use events even when a direct usable target hit occurs.

---

## Changelog

### v0
- Initial draft

### v1
- Add technical specs for lab analyzer trash interaction gating and placement suppression.

### v2
- Add direct-use gating on trash interactions to prevent invalid use events.

---

## Blocker
