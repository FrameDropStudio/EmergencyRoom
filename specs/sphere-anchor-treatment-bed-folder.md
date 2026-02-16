# Feature: sphere-anchor-treatment-bed-folder

## Status: APPROVED

## Requirements

### Problem
Players carrying the treatment bed folder need a reliable, consistent way to return it to its anchor, matching anchored item behavior already used elsewhere. Today, confirm-based return is not consistently available in the intended way, and cancel should also return the folder.

### What the Player Can Do
- While carrying the treatment bed folder, the player can aim at the folder’s anchor sphere and press confirm to return the folder to its anchor.
- While carrying the treatment bed folder, the player can press cancel to return it to its anchor.
- If the player presses confirm while not aiming at the anchor sphere, the folder does not return.

### Acceptance Criteria
- Carrying treatment bed folder + aiming at anchor sphere + confirm returns folder to anchored spot.
- Carrying treatment bed folder + confirm without aiming anchor sphere does not return folder.
- Carrying treatment bed folder + cancel returns folder to anchored spot.
- Return behavior is intentional (aim-gated for confirm), not automatic on every confirm while carrying.
- Existing anchored return behavior for reference papers remains unchanged.

### Out of Scope
- Redesigning folder UI/widget behavior.
- Changing unrelated item confirm/cancel interactions.
- Introducing new anchor visuals or tutorial prompts.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - Contains folder anchor return logic, carry-state handling, and trace-gated anchored return implementation.
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` - Declares anchored carry interface methods used by player input flow.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Routes confirm/cancel input and calls anchored item return-from-trace behavior.
- `Source/LOD/Public/Interfaces/EMRAnchoredCarryItemInterface.h` - Shared anchored item contract used by confirm/cancel return paths.
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` - Known-good behavior pattern for “aim anchor sphere + confirm to return”.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Assigns the treatment bed folder anchor transform from the bed’s folder anchor.

### Existing Patterns
- Anchored items use a fixed anchor and a dedicated trace target component that is only targetable while carried.
- Confirm return is server-authoritative and trace-gated through the anchored carry item interface.
- Cancel return for anchored items is routed through a server request that validates the carried actor via the anchored interface.
- Reference paper behavior is the parity pattern for treatment folder return flow.

### Terminology
- Treatment bed folder: patient folder item linked to a treatment bed.
- Anchor sphere: return target players must aim at for confirm-based return.
- Anchored carry item: carriable item that returns to a predefined anchor location.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - fix anchored confirm trace filtering so the folder anchor sphere can actually be hit.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - no code change expected; validate existing cancel path remains the authoritative return flow for anchored items.

### Data Structures

```cpp
// EMRTreatmentBedFolder.cpp (inside TryReturnToAnchorFromTrace)
FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TreatmentFolderReturnTrace), false, RequestingActor);
QueryParams.AddIgnoredActor(RequestingActor);
// Do NOT ignore `this`, otherwise the trace can never hit ReturnTraceComponent on this actor.
```

```cpp
// Existing cancel path remains unchanged and must keep working.
// EMRPlayerCharacter.cpp
if (AbilityInputID == EAbilityInputID::Cancel && TryHandleAnchoredCarryItemCancelInput(AbilityInputID))
{
    return;
}
```

### Implementation Steps
1. In `AEMRTreatmentBedFolder::TryReturnToAnchorFromTrace`, remove self-actor ignore from collision query setup (`QueryParams.AddIgnoredActor(this)`).
2. Keep component-ignore filtering as-is so only `ReturnTraceComponent` remains hittable on the folder actor.
3. Keep confirm input routing in `AEMRPlayerCharacter::Server_HandleConfirmInteraction` unchanged (it already calls `EMRReturnToAnchorFromTrace` for anchored carry items).
4. Keep cancel input routing unchanged (`TryHandleAnchoredCarryItemCancelInput` -> `Server_RequestAnchoredCarryItemReturn` -> `EMRReturnToAnchor`).
5. Build touched file(s) to ensure compile validity.

### WorldEvents
- No new WorldEvents.
- No new gameplay tags.
- No new RPCs.
- Authoritative state mutation remains server-side via existing anchored-return path.

### Critical Constraints
- Confirm return for treatment folder must be trace-gated by anchor sphere aim.
- Confirm must not auto-return treatment folder when crosshair is not on the anchor sphere.
- Cancel return must continue to work through the generic anchored carry interface path.
- Keep behavior for reference paper and other anchored items unchanged.
- Do not add treatment-folder-specific branching in player input routing.

### Edge Cases
- Requesting actor has invalid view direction: confirm return safely fails.
- Folder has no fixed anchor yet: confirm/cancel return safely no-op.
- Return trace component is missing/invalid: confirm return safely fails.
- Player presses cancel while not carrying anchored item: existing cancel behavior remains unchanged.
- Player presses confirm while carrying folder and aiming non-anchor target: no return.

### Acceptance Criteria
- Carrying treatment folder + aiming anchor sphere + confirm returns folder to anchor.
- Carrying treatment folder + confirm without aiming anchor sphere does not return folder.
- Carrying treatment folder + cancel returns folder to anchor.
- No behavior change for pathology reference papers.
- Project compiles after the fix.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRTreatmentBedFolder` already implements `IEMRAnchoredCarryItemInterface`, so cancel path can stay generic.
- [x] Existing confirm routing already calls `EMRReturnToAnchorFromTrace` for carried anchored items.
- [x] Ignoring the carried actor (`this`) in folder confirm trace prevents hitting the folder’s own return-trace component.
- [x] The repository has no `specs/README.md`; using the established local spec structure from existing files is acceptable for this feature.
- [ ] Existing treatment-folder blueprint instances do not override anchor trace collision setup in a way that bypasses this fix.
- [ ] Runtime PIE host/client test will confirm no regression in carry, return, and patient-card behavior.

## Rejected Approaches

### Approach: Add treatment-folder special-case logic in player confirm routing
**Tried**: Prototyped explicit `AEMRTreatmentBedFolder` branching in `AEMRPlayerCharacter::Server_HandleConfirmInteraction` before generic anchored-interface handling.  
**Failed because**: Increases coupling in player core input flow and duplicates anchored-item responsibility already encapsulated by the interface.  
**Lesson**: Keep item-specific trace semantics inside the item actor implementation.

### Approach: Keep `QueryParams.AddIgnoredActor(this)` and rely on component filtering
**Tried**: Existing behavior in treatment-folder trace helper.  
**Failed because**: Actor-level ignore suppresses hits for all components on the actor, including the return trace sphere, so confirm cannot succeed.  
**Lesson**: Ignore only non-target components, not the whole actor, when tracing against an internal anchor sphere.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype removed `QueryParams.AddIgnoredActor(this)` in `AEMRTreatmentBedFolder::TryReturnToAnchorFromTrace`.  
**Worked**: Targeted Rider build for `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` succeeded.  
**Failed**: No compile failures in prototype pass.  
**Wrong Assumptions**: None in this round.  
**Spec Changes**: Promoted self-ignore removal as required implementation step.

### Round 2
**Tested**: Temporary prototype added treatment-folder-specific confirm-return branch in `AEMRPlayerCharacter::Server_HandleConfirmInteraction` and compiled `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`.  
**Worked**: Compile succeeded; alternative is technically feasible.  
**Failed**: Architectural quality failed (unnecessary player-level coupling to one item type).  
**Wrong Assumptions**: Assuming player special-casing might be needed was incorrect; generic anchored interface path already provides required routing.  
**Spec Changes**: Locked `EMRPlayerCharacter.cpp` to no-code-change in final implementation; retained folder-actor-only fix scope.

## Changelog
- v0.1: Initial technical spec with root-cause fix for treatment-folder anchor-sphere confirm return and cancel-path validation.
- v0.2: Added second-pass prototype validation and explicitly rejected player confirm special-casing to keep coupling low.
