# Feature: fix-name-widget-paper-reference

## Status: APPROVED

## Requirements

### Problem
When a player picks up the pathology reference paper, aiming at the paper’s old world spot can still show that paper’s interactable display name.  
For the carrier, this looks like a false/ghost interaction prompt on an empty spot.

### What the Player Can Do
- The player can still see and use the paper’s display name prompt when the paper is at rest in the world.
- After picking up the paper, the carrying player no longer sees that paper’s display name when aiming at the old spot/anchor location.
- While carrying, the player can still return the paper through the existing return behavior.
- After returning the paper, normal display-name behavior resumes.

### Acceptance Criteria
- Before pickup: the pathology reference paper display name appears as expected when aimed at.
- During carry: the carrying player does not see that paper’s interactable display name while aiming at the previous spot/anchor area.
- During carry: no lingering/ghost name prompt appears for that paper at its old location.
- Return flow still works (existing confirm/cancel return behavior remains functional).
- After return: the paper again shows its display name when aimed at in world.
- Applies to pathology reference paper behavior (both paper variants).

### Out of Scope
- Redesigning the global interaction/name-widget system.
- Changing unrelated interactable actors.
- Changing reference paper content/UI layout itself.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` - owns paper carry/anchor-trace behavior and carried-state transitions.
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h` - declares paper actor interfaces and anchor-related components.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - client target selection path that picks interactables by visibility + interface + enabled state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - `HandleInteractableTargetChanged` applies highlight and shows/hides interactable name widgets.
- `Source/LOD/Private/Interaction/EMRInteractableComponent.cpp` - actual show/hide name-widget implementation.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - base item `IsInteractableEnabled` / display-name interface behavior used by reference paper.
- `Source/LOD/Private/Interaction/EMROxygenMask.cpp` - existing carry-state-aware interactable gating pattern.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - anchored carry item with fixed return trace pattern used for parity checks.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - anchored carry item return trace/collision pattern used for parity checks.
- `specs/fix-reference-paper-anchor.md` - prior anchor-fix context for paper return targeting.
- `specs/improve-paper-reference-while-seat.md` - prior cancel-priority behavior for anchored carried paper.

### Existing Patterns
- Interaction feedback is centralized: detection component updates target, player character toggles highlight/name widget.
- Interactable eligibility is filtered through `IEMRInteractableInterface::IsInteractableEnabled`.
- Anchored carry return is handled via `IEMRAnchoredCarryItemInterface` in server confirm/cancel flows.
- Carry-state-specific interactable suppression already exists in other item types (pattern to mirror).

### Terminology
- `Reference paper`: carried pathology info paper actor.
- `Anchor/spot`: fixed return location used while paper is carried.
- `Interactable display name`: world prompt widget shown on target focus.
- `Carrying player`: local player currently holding the item.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h`
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h
public:
    virtual bool IsInteractableEnabled_Implementation() const override;
```

```cpp
// Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp
bool AEMRPathologyReferencePaperActor::IsInteractableEnabled_Implementation() const
{
    if (!Super::IsInteractableEnabled_Implementation())
    {
        return false;
    }

    const UEMRCarryableComponent* Carryable = GetCarryableComponent();
    return !(Carryable && Carryable->IsCarried());
}
```

### Implementation Steps
1. Add `IsInteractableEnabled_Implementation()` override declaration in `AEMRPathologyReferencePaperActor` header.
2. Implement the override in the paper actor cpp:
   - keep base gate by calling `Super::IsInteractableEnabled_Implementation()`;
   - return `false` while `UEMRCarryableComponent::IsCarried()` is true;
   - return `true` only when not carried and base checks pass.
3. Keep existing anchor-return mechanics untouched:
   - `UpdateAnchorTraceCollision(...)` keeps anchor trace blocking while carried;
   - `EMRReturnToAnchorFromTrace`/cancel return flows remain unchanged.
4. Validate compile for both header/cpp touches.

### WorldEvents
- No new WorldEvents, delegates, or gameplay tags are introduced.
- Existing authoritative anchored-return flow remains:
  - Confirm while carrying: `AEMRPlayerCharacter::Server_HandleConfirmInteraction` -> `IEMRAnchoredCarryItemInterface::EMRReturnToAnchorFromTrace`.
  - Cancel while carrying anchored item: `Server_RequestAnchoredCarryItemReturn` -> `EMRReturnToAnchor`.
- This feature is a client/server read-path eligibility change (`IsInteractableEnabled`) and does not add state mutation channels.

### Critical Constraints
- Do not disable or alter anchor trace collision while carried; confirm-return targeting must continue to work.
- Do not modify player confirm/cancel routing or anchored return authority rules.
- Preserve server-authoritative gameplay state mutation (no widget/UI-driven state changes).
- Keep behavior scoped to pathology reference paper actor class only.
- Maintain identical behavior across both paper variants (exam/treatment).

### Edge Cases
- During carry replication transition, one frame may still use previous eligibility state; next detection tick self-corrects.
- If carryable component is missing unexpectedly, fallback remains base behavior (safe non-crash path).
- If external systems disable paper interaction through base component state, this override must still respect that (`Super` gate).
- Dedicated server has no local detection/name widget usage; behavior remains client-facing.

### Acceptance Criteria
- Carried pathology paper is not considered interactable by detection while carried.
- Carried player no longer gets paper name widget by aiming at the old anchor spot.
- Confirm/cancel anchored return still works while carrying.
- After return to anchor, paper becomes interactable again and name widget appears normally.
- Code compiles with modified files.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRInteractableDetectionComponent::FindBestInteractable` always checks `IEMRInteractableInterface::Execute_IsInteractableEnabled` before a target can drive name-widget feedback.
- [x] Anchored carried-item return (`Server_HandleConfirmInteraction` carried path) does not depend on `IsInteractableEnabled` of the carried actor.
- [x] `AEMRPathologyReferencePaperActor` already includes/has access to `UEMRCarryableComponent` in cpp for carry-state checks.
- [ ] No Blueprint child of pathology reference paper overrides `IsInteractableEnabled` in a way that bypasses this C++ behavior.
- [ ] Runtime multiplayer PIE validates no regressions in anchor return interaction feel.

## Rejected Approaches

### Approach: Disable anchor trace collision while paper is carried
**Tried**: Considered turning off anchor trace blocking to prevent old-spot targeting.  
**Failed because**: Confirm-based return relies on that trace target while carried, so this would break expected return interaction.  
**Lesson**: Keep anchor trace active; gate interactable eligibility instead.

### Approach: Add player-character-specific suppression logic for paper in target-feedback flow
**Tried**: Considered hardcoded special-case suppression in `AEMRPlayerCharacter::HandleInteractableTargetChanged`.  
**Failed because**: Adds coupling from player controller flow to one actor type and duplicates eligibility logic that already exists in interaction interface checks.  
**Lesson**: Keep paper-specific eligibility in the paper actor.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added `AEMRPathologyReferencePaperActor::IsInteractableEnabled_Implementation()` to return false while `Carryable->IsCarried()`.  
**Worked**: Rider targeted build for paper actor header/cpp succeeded.  
**Failed**: Runtime PIE/multiplayer behavior not executed in architect phase.  
**Wrong Assumptions**: None invalidated in compile validation.  
**Spec Changes**: Locked design to carry-state eligibility override on paper actor instead of anchor-trace/camera-flow changes.

### Round 2
**Tested**: Re-applied the same override shape from Technical Specs and re-ran targeted Rider build for the paper actor header/cpp after a fresh pass read.  
**Worked**: Targeted build succeeded again; no additional includes, signature changes, or callsite changes were required.  
**Failed**: Runtime interaction checks (host/client aiming at old spot during carry) still not executed in architect phase.  
**Wrong Assumptions**: None newly invalidated.  
**Spec Changes**: No structural spec changes required after second validation pass.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes.
- `v0.2` - Architect pass 1 added Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.3` - Architect pass 2 revalidated final implementation shape (Round 2) with no further structural changes.
- `v0.2-note` - `specs/README.md` is not present in this repository; spec format follows existing `specs/*.md` conventions.
