# Feature: Fix Reference Paper Anchor

## Status: APPROVED

## Requirements

### Problem
When a player picks up a reference paper, the paper's return anchor no longer feels fixed in the room. This makes it hard for players to understand where to return the paper and breaks spatial consistency.

### What the Player Can Do
- The player can pick up a pathology reference paper from its normal world position.
- While carrying the paper, the player can identify and target the return anchor at its original world location.
- The player can press cancel to return the paper to that fixed anchor location.
- The player can press confirm while aiming at the anchor to return the paper to that same fixed location.
- When the paper is not being carried, the anchor is not targetable.

### Acceptance Criteria
- While the paper is carried, the anchor stays at the original placed location in the world.
- The anchor does not move with the carried paper or the player.
- Cancel input returns the carried paper to its fixed anchor location.
- Confirm input returns the carried paper only when the player is targeting the anchor.
- When the paper is not carried, confirm cannot target/trigger the anchor.
- Both reference paper variants (Exams and Treatments) follow identical anchor behavior with no variant-specific coupling.

### Out of Scope
- Redesigning reference paper UI content/layout.
- Changing non-reference anchored item behavior unless required for consistency.
- Creating new gameplay interactions beyond fixed-anchor return behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` - Current anchor setup, return-trace logic, and return-to-anchor behavior for the paper.
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h` - Actor component layout (anchor point, trace sphere, fixed placement component).
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm/cancel input routing and authoritative anchored-return calls.
- `Source/LOD/Public/Interfaces/EMRAnchoredCarryItemInterface.h` - Shared anchored-carry contract used by player flow.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - Existing anchored carry item behavior used as parity reference.
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - Pattern where an external world actor assigns fixed anchor transform and trace component.
- `Source/LOD/Private/Interaction/EMRFixedPlacementComponent.cpp` - Replicated anchor transform storage used by anchored items.

### Existing Patterns
- Anchored return behavior is handled through `IEMRAnchoredCarryItemInterface` and server-authoritative calls from player input flow.
- Confirm return-to-anchor is gated by line trace hitting a dedicated anchor trace component.
- Toilet cleaner anchor is assigned from a separate world anchor actor/component, then returned to anchor.
- Anchor trace collision is toggled by carry state, so targeting is only enabled while carried.

### Terminology
- `Reference paper`: pathology paper item the player can carry.
- `Anchor`: fixed return location associated with one carryable item.
- `Anchor sphere / return trace`: trace target used to validate confirm-based return.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h`
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h
protected:
    void SyncAnchorTraceToFixedAnchor(bool bForce);
```

```cpp
// Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp
void AEMRPathologyReferencePaperActor::SyncAnchorTraceToFixedAnchor(bool bForce)
{
    if (!FixedPlacementComponent || !FixedPlacementComponent->HasAnchor() || !AnchorTraceComponent)
    {
        return;
    }

    const FTransform AnchorTransform = FixedPlacementComponent->GetAnchorTransform();
    const bool bNeedsSync = bForce || !AnchorTraceComponent->GetComponentTransform().Equals(AnchorTransform, 0.1f);
    if (bNeedsSync)
    {
        AnchorTraceComponent->SetWorldTransform(AnchorTransform);
    }
}
```

```cpp
// Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp
void AEMRPathologyReferencePaperActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // Keep the trace target fixed at anchor world-space even while the paper actor is attached to a carrier.
    SyncAnchorTraceToFixedAnchor(false);

    if (!HasAuthority())
    {
        return;
    }

    // existing carry-state collision toggling remains unchanged
}
```

### Implementation Steps
1. Add `SyncAnchorTraceToFixedAnchor(bool bForce)` to `AEMRPathologyReferencePaperActor`.
2. In `BeginPlay`, keep existing server anchor initialization (`SetAnchorTransform`, `SetReturnTraceComponent`, `ReturnToAnchor`) and then call `SyncAnchorTraceToFixedAnchor(true)` so the trace starts at the fixed world anchor.
3. In `SetAnchorTransform`, keep existing fixed-placement anchor write and call `SyncAnchorTraceToFixedAnchor(true)` so runtime anchor updates immediately move only the anchor trace target, not the paper behavior.
4. In `Tick`, call `SyncAnchorTraceToFixedAnchor(false)` on all roles before authority checks; retain existing authority-only `bWasCarried`/collision state toggling.
5. Keep `UpdateAnchorTraceCollision` behavior as-is so anchor targeting remains enabled only while carried.
6. Do not modify confirm/cancel input routing in player character; existing anchored-item flow already supports this requirement.

### WorldEvents
- No new WorldEvents or gameplay tags are introduced.
- Existing confirm and cancel flows remain:
  - Confirm route: `AEMRPlayerCharacter::Server_HandleConfirmInteraction` -> `IEMRAnchoredCarryItemInterface::EMRReturnToAnchorFromTrace`.
  - Cancel route: `AEMRPlayerCharacter::Server_RequestAnchoredCarryItemReturn` -> `IEMRAnchoredCarryItemInterface::EMRReturnToAnchor`.
- Anchor transform synchronization is local actor state maintenance and does not add new event-system publishers/subscribers.

### Critical Constraints
- `ReturnToAnchor`, `SetAnchorTransform`, and collision toggles remain server-authoritative.
- Anchor trace component must remain non-targetable while item is not carried.
- Both paper variants must use the same class behavior with no variant-specific branches.
- No coupling changes to player input logic or other anchored item classes.
- Any new editor-exposed UPROPERTY added during implementation must use `Category = "EMR|..."`.

### Edge Cases
- Client receives anchor transform replication late: trace sync should no-op until `FixedPlacementComponent->HasAnchor()` is true, then self-correct.
- Item is carried before local anchor sync executes in a frame: trace may be stale for one frame but re-syncs next tick.
- Anchor is redefined at runtime: forced sync path in `SetAnchorTransform` updates trace target immediately.
- Missing/invalid anchor component: sync helper exits safely without gameplay side effects.
- Non-reference anchored items are unaffected because changes are isolated to paper actor class.

### Acceptance Criteria
- While carrying a reference paper, the anchor trace target stays at original world anchor location.
- The anchor trace target does not follow the carried actor/player transform.
- Cancel returns carried paper to fixed anchor as before.
- Confirm returns carried paper only when targeting the fixed anchor trace.
- Anchor remains non-targetable when paper is not carried.
- Exams and Treatments paper variants behave identically.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Continuously syncing anchor trace world transform in `Tick` compiles with current `AEMRPathologyReferencePaperActor` setup.
- [x] Introducing a private/protected sync helper compiles cleanly in both header and cpp.
- [x] Existing player confirm/cancel anchored-item path already satisfies interaction requirements without additional routing changes.
- [ ] Existing blueprint instances do not override component setup in a way that bypasses class-level anchor-trace sync.
- [ ] Runtime PIE validation will confirm perceived anchor stability for host and clients.

## Rejected Approaches

### Approach: Create separate world anchor actor per paper
**Tried**: Move paper anchor trace ownership to a separate actor (toilet-slot style).  
**Failed because**: Adds map wiring and asset coupling for a behavior already encapsulated in the paper actor.  
**Lesson**: Keep this fix local to the paper class for lower risk and identical behavior across both variants.

### Approach: Rely only on `SetUsingAbsoluteLocation/Rotation/Scale`
**Tried**: Keep current absolute transform flags only and avoid runtime syncing.  
**Failed because**: Current behavior still reproduces “anchor follows carried item” in gameplay, so absolute flags alone are not sufficient in this setup.  
**Lesson**: Explicit world-space sync is needed to enforce stable anchor trace position.

### Approach: Handle anchor locking in player confirm/cancel code
**Tried**: Rework trace source in `AEMRPlayerCharacter` instead of item actor.  
**Failed because**: Couples player input orchestration to one item’s anchor internals and violates item encapsulation.  
**Lesson**: Keep anchor-position ownership in `AEMRPathologyReferencePaperActor`.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype patch adding direct `SetWorldTransform(FixedPlacementComponent->GetAnchorTransform())` call each paper-actor tick before authority checks.  
**Worked**: Targeted Rider build succeeded for `EMRPathologyReferencePaperActor.cpp`; compile feasibility confirmed.  
**Failed**: Did not validate final maintainable method shape (single-line prototype only).  
**Wrong Assumptions**: None invalidated.  
**Spec Changes**: Added requirement for role-agnostic (all roles) trace sync in tick.

### Round 2
**Tested**: Temporary full-shape prototype with `SyncAnchorTraceToFixedAnchor(bool bForce)` helper, calls from `BeginPlay`, `SetAnchorTransform`, and `Tick`.  
**Worked**: Targeted Rider build succeeded for both paper actor header/cpp, validating proposed implementation structure.  
**Failed**: No runtime PIE/multiplayer playtest in architect phase.  
**Wrong Assumptions**: None invalidated at compile-time.  
**Spec Changes**: Locked implementation order and helper API in Technical Specs.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added full Technical Specs, Assumptions, Edge Cases, Rejected Approaches, and Prototype Validation Round 1.
- `v0.3` - Ran second architect validation pass with full-shape prototype and refined Technical Specs/Assumptions.
- `v0.3-note` - `specs/README.md` is not present in this repository; architect passes followed existing `specs/*.md` conventions.
