# Feature: hide-hand-mesh

## Status: APPROVED

## Requirements

### Problem
When the player picks up an item, they currently see two representations at once in first-person:
1) the world item attached to their hand, and
2) the first-person carry mesh near the camera.

This double-visual should be removed for clarity.

### What the Player Can Do
- The player picks up items with Confirm exactly as today.
- While carrying an item, the local carrier sees only the first-person carry representation.
- The local carrier does not see the hand-attached world mesh of that carried item.
- Other players still see the carried world item in the carrier's hand.
- This behavior applies to all carried items (current and future), with one explicit exception: in Hub phase, the hand-held Hub tablet mesh remains visible.

### Acceptance Criteria
- On pickup, the local carrier sees first-person carry visuals without the duplicated hand-held world mesh.
- Remote players still see the carried item attached in the carrier's hand.
- On drop/place, normal world visibility returns for the former carrier and other players.
- The rule applies uniformly to all carried items unless the item/state is the Hub tablet exception.
- In Hub phase, the Hub tablet mesh is never hidden by this feature.

### Out of Scope
- Changing Confirm input, pickup/drop gameplay logic, or GAS flow.
- Creating new item assets or changing socket/mesh authoring.
- Redesigning first-person carry layout/tuning beyond visibility behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Local first-person carry preview and carried-actor refresh logic.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - First-person carry component declarations and refresh API.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - Server pickup/drop execution path.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Replicated carry attach/detach handling for all clients.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - Carryable replication fields and attachment contract.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - World item pickup attach implementation.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Item carry socket and pickup/drop public API.
- `Source/LOD/Public/Interfaces/EMRFirstPersonCarryViewInterface.h` - Existing first-person carry view pattern.
- `Source/LOD/Public/Interfaces/EMRAnchoredCarryItemInterface.h` - Anchored carried-item behaviors relevant to "all carried items".
- `Source/LOD/Private/Framework/EMRHubGameState.cpp` / `Source/LOD/Public/Framework/EMRHubGameState.h` - Hub-phase state context likely needed for exception gating.

### Existing Patterns
- Local-only first-person visuals are already owner-scoped (`SetOnlyOwnerSee(true)`).
- Carried world actor attachment is replicated via `UEMRCarryableComponent` (`AttachToMesh`, `OnRep_Carried`).
- Confirm interaction routes to gameplay event `EMR.Event.Item.Pick`, then server ability handles pickup.
- Hub tablet visibility already has dedicated state updates in player character logic.

### Terminology
- **Confirm input**: interaction input used to pick/place/use.
- **Carried item**: actor with `UEMRCarryableComponent` attached to player hand.
- **First-person carry mesh/widget**: local camera-proximal visual for carrier only.
- **Hub phase**: pre-run hub gameplay state where tablet is used.
- **Hub tablet**: dedicated in-hand tablet actor/mesh used in hub flow.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h`
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRCarryableComponent.h
UCLASS(ClassGroup = (EMR), Blueprintable, BlueprintType, meta = (BlueprintSpawnableComponent))
class LOD_API UEMRCarryableComponent : public UActorComponent
{
    GENERATED_BODY()

private:
    void ApplyLocalCarrierMeshVisibility();
    void RestoreLocalCarrierMeshVisibility();

    TArray<TWeakObjectPtr<UMeshComponent>> LocallyHiddenMeshComponents;
    TArray<uint8> LocallyHiddenMeshPreviousHiddenState;
};
```

```cpp
// Source/LOD/Private/Interaction/EMRCarryableComponent.cpp
void UEMRCarryableComponent::ApplyLocalCarrierMeshVisibility()
{
    // Restore previous hidden state first in case carrier switched.
    RestoreLocalCarrierMeshVisibility();

    if (!bIsCarried || !CurrentCarrierActor)
    {
        return;
    }

    const APawn* CarrierPawn = Cast<APawn>(CurrentCarrierActor.Get());
    if (!CarrierPawn || !CarrierPawn->IsLocallyControlled())
    {
        return; // Remote clients keep seeing the world hand mesh.
    }

    AActor* OwnerActor = GetOwner();
    if (!OwnerActor)
    {
        return;
    }

    TArray<UMeshComponent*> MeshComponents;
    OwnerActor->GetComponents(MeshComponents);

    for (UMeshComponent* MeshComponent : MeshComponents)
    {
        if (!MeshComponent || MeshComponent->IsA<UWidgetComponent>())
        {
            continue; // Hide mesh only, keep carried world widgets unaffected.
        }

        LocallyHiddenMeshComponents.Add(MeshComponent);
        LocallyHiddenMeshPreviousHiddenState.Add(MeshComponent->bHiddenInGame ? 1 : 0);
        MeshComponent->SetHiddenInGame(true);
    }
}
```

### Implementation Steps
1. Add local-only carried mesh visibility helpers to `UEMRCarryableComponent`.
- Introduce `ApplyLocalCarrierMeshVisibility()` and `RestoreLocalCarrierMeshVisibility()`.
- Track each modified mesh component and its previous hidden state so visibility can be restored exactly.
- Use weak component references in tracking state to avoid holding strong references to components during transient carry transitions.

2. Apply hide rule only for local carrier view.
- In `ApplyLocalCarrierMeshVisibility()`, require:
  - `bIsCarried == true`
  - `CurrentCarrierActor` resolves to a locally controlled pawn.
- Hide mesh components on the carried actor itself, excluding `UWidgetComponent`.

3. Integrate helper calls into carry lifecycle.
- On attach path (`AttachToMesh`), call `ApplyLocalCarrierMeshVisibility()` after attach state is established.
- On replicated attach path (`OnRep_Carried` when `bIsCarried == true`), call `ApplyLocalCarrierMeshVisibility()`.
- On drop path (`DropAtLocation`) and replicated drop path (`OnRep_Carried` when `bIsCarried == false`), call `RestoreLocalCarrierMeshVisibility()`.

4. Preserve Hub tablet exception.
- Do not add any visibility mutation to `AEMRHubTabletActor` or Hub tablet state flow.
- Keep this feature scoped to carryable actors only (`UEMRCarryableComponent`).

### WorldEvents
- No new gameplay events are introduced.
- Existing authoritative item carry state remains unchanged:
  - Publisher: item interaction gameplay event (`EMR.Event.Item.Pick`) and existing abilities.
  - Subscriber: `UEMRCarryableComponent` carry attach/drop paths.
- This feature mutates local render visibility only; no new replicated gameplay state is added.

### Critical Constraints
- The server-authoritative carry state (`bIsCarried`, carrier actor/socket, attach flow) must remain unchanged.
- Visibility mutation must be local-view only; remote players must continue to see carried items.
- Hub tablet visuals and interaction flow must remain unchanged in Hub phase.
- Visibility restoration must preserve original per-component hidden state to avoid permanent hidden meshes.
- Keep implementation low-coupling: no new hard references from carry system to Hub-specific classes.

### Edge Cases
- Carried actor has multiple mesh components: all non-widget mesh components should be hidden for local carrier.
- Carried actor has zero mesh components: helper no-ops safely.
- Carried actor switches quickly (drop then pick another): previous actor mesh visibility must be restored first.
- Carried actor destroyed while hidden locally: restoration should tolerate stale pointers safely.
- Listen server host carrying an item: local hide should still apply on host view (attach path handles this).
- Items with carried world widget components: widget components remain visible because only mesh components are hidden.

### Acceptance Criteria
- Local carrier no longer sees the carried world hand mesh while item is carried.
- Local carrier still sees first-person carry visuals and interactions unchanged.
- Other players continue to see the world carried mesh on the carrier.
- Drop/place restores world carried mesh visibility for former carrier.
- Hub tablet remains visible in Hub phase as before.

## Assumptions
- [x] `UEMRCarryableComponent` is the shared carry path for the world items targeted by this feature.
- [x] `AEMRHubTabletActor` is not a carryable actor and is controlled by separate Hub tablet state flow.
- [x] Compile prototype confirms local-only check via `APawn::IsLocallyControlled()` is viable in carryable component lifecycle.
- [x] Excluding `UWidgetComponent` from hide operations keeps carried world widget interactions intact.
- [x] Hub tablet is a distinct actor (`AEMRHubTabletActor`) with no `UEMRCarryableComponent`; carry-scope implementation does not affect it.
- [ ] Future carried actors will continue to use mesh components (or compatible render components) that can be hidden via this approach.

## Rejected Approaches

### Approach: Hide carried world mesh from `AEMRPlayerCharacter::RefreshFirstPersonCarriedItem()`
**Tried**: Considered implementing hide/unhide in player refresh timer loop.  
**Failed because**: Ties visibility behavior to one character implementation and polling cadence; weaker future-proofing for all carryable actors.  
**Lesson**: Carry visibility belongs in the carry system lifecycle (`UEMRCarryableComponent`), not player preview refresh.

### Approach: Use `SetOnlyOwnerSee` / owner-based visibility on carried mesh components
**Tried**: Considered relying on owner-visibility flags for carried actor meshes.  
**Failed because**: Ownership of carried actor is not guaranteed to be consistently set for this rendering purpose in current flow.  
**Lesson**: Local explicit hide/unhide is deterministic and decoupled from actor-owner assumptions.

### Approach: Hide whole carried actor (`SetActorHiddenInGame`)
**Tried**: Considered hiding the actor instead of meshes.  
**Failed because**: Risks hiding carried world widgets and other non-mesh visuals that may be needed while carried.  
**Lesson**: Hide only mesh components and exclude widget components.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in `UEMRCarryableComponent` adding local-only mesh hide/unhide hooks in attach/drop/replication paths, excluding `UWidgetComponent`.  
**Worked**:
- Prototype compiled successfully via Rider MCP targeted build for:
  - `Source/LOD/Public/Interaction/EMRCarryableComponent.h`
  - `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp`
- Existing carry lifecycle has clean insertion points for local-only render updates (`AttachToMesh`, `DropAtLocation`, `OnRep_Carried`).
- Hub tablet remains unaffected because it does not use `UEMRCarryableComponent`.  
**Failed**:
- Runtime multiplayer PIE validation was not performed in architect phase.  
**Wrong Assumptions**:
- None invalidated in compile prototype.  
**Spec Changes**:
- Chose carry-component lifecycle integration over player timer-based visibility logic.

### Round 2
**Tested**: Refined prototype state tracking to weak references (`TWeakObjectPtr<UMeshComponent>`) plus byte hidden-state cache, then recompiled touched carryable files.  
**Worked**:
- Second targeted Rider build succeeded after weak-reference refinement.
- Weak-reference tracking cleanly supports component lifetime churn during carry/drop replication.  
**Failed**:
- Runtime multiplayer behavioral verification is still pending (architect phase compile-only validation).  
**Wrong Assumptions**:
- None invalidated.  
**Spec Changes**:
- Updated technical data structure to weak reference tracking for local visibility restoration state.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1 from compile-validated prototype.
- `v0.3` - Refined local visibility state tracking to weak references and added Prototype Validation Round 2.
- `v0.2-note` - `specs/README.md` is not present in this repository; architect pass follows existing `specs/*.md` structure in-repo.
