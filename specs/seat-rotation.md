# Feature: Seat rotation

## Status: APPROVED

## Requirements

### Problem
When the player sits at the reception machine, rotating the camera does not rotate the visible seat mesh with the player’s body, breaking the seated experience for all players.

### What the Player Can Do
- While seated at the reception machine, the player can look left/right and see the seat mesh rotate with their body (yaw only).
- Other players can see the seated player’s seat mesh rotate with the seated player’s body.
- When the player stops being seated, the seat returns to its normal position and no longer follows the player.

### Acceptance Criteria
- While seated, yaw rotation of the player’s body causes the seat mesh to rotate with it; pitch does not affect the seat.
- The seat rotation is visible to other players in multiplayer (replicated).
- The seat mesh does not drift or lag behind the seated player’s body.
- On unseat, the seat mesh returns to its original placement on the reception machine.
- Existing seating/interaction behavior remains unchanged aside from the seat-follow behavior.

### Out of Scope
- Any changes to how seating is initiated or how the player is attached to the machine.
- Changes to UI, input bindings, or unrelated interactables.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Seating flow, seat mesh attach/detach logic, and current seat mesh attachment behavior.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Seat-related components and replication of `SeatedPlayer`.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Seated camera transition and body rotation behavior (`SetSeatedRotateBodyWithCamera`).
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Seated state flags and camera/mesh references for seating.

### Existing Patterns
- Seating uses `AEMRReceptionMachine::SeatPlayer()` to attach the player to a seat component and sets `SetSeatedRotateBodyWithCamera(true)`.
- Seat mesh is currently attached to the player’s mesh via `AttachSeatMeshToPlayer()` with `KeepWorldTransform`.
- Camera transitions to a seated socket on the player mesh and the player uses controller yaw when seated.

### Terminology
- “SeatMesh” = the static mesh component on the reception machine representing the chair.
- “SeatPoint” = arrow component used as seat transform for the player when seating.
- “Seated” = player state toggled via `SetIsSeated(true)` and `SetSeatedRotateBodyWithCamera(true)`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - add replicated yaw offset state, follow flags, and tick/OnRep helpers for seat rotation sync.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - update seating attachment fallback and implement server-driven yaw follow with replication.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRReceptionMachine.h
public:
    virtual void Tick(float DeltaSeconds) override;

private:
    void UpdateSeatMeshYawFromPlayer();
    void ApplySeatMeshYawOffset();

    UFUNCTION()
    void OnRep_SeatMeshYawOffset();

    UPROPERTY(Transient)
    bool bSeatMeshFollowYaw = false;

    UPROPERTY(Transient)
    FRotator SeatMeshBaseWorldRotation = FRotator::ZeroRotator;

    UPROPERTY(Transient)
    float SeatMeshInitialPlayerYaw = 0.f;

    UPROPERTY(ReplicatedUsing = "OnRep_SeatMeshYawOffset")
    float SeatMeshYawOffset = 0.f;
```

### Implementation Steps
1. **Prevent cyclic attachments**: in `SeatPlayer`, pick `AttachComponent = SeatAttachComponent ? SeatAttachComponent : GetRootComponent()` (do not default to `SeatMesh`).
2. Add replicated yaw offset state in `AEMRReceptionMachine` and register with `DOREPLIFETIME`.
3. Enable ticking for the machine but keep it disabled by default (`PrimaryActorTick.bCanEverTick = true`, `SetActorTickEnabled(false)`).
4. Update `AttachSeatMeshToPlayer` to:
   - Cache original attach parent + relative transform (existing).
   - Cache `SeatMeshBaseWorldRotation` and `SeatMeshInitialPlayerYaw`.
   - Reset `SeatMeshYawOffset = 0`, set `bSeatMeshFollowYaw = true`.
   - Call `ApplySeatMeshYawOffset()` and enable tick only on server.
5. Implement `Tick` (server only) to call `UpdateSeatMeshYawFromPlayer()` while `bSeatMeshFollowYaw` and `SeatedPlayer` are valid.
6. In `UpdateSeatMeshYawFromPlayer`, compute yaw delta via `FMath::FindDeltaAngleDegrees(SeatMeshInitialPlayerYaw, SeatedPlayer->GetActorRotation().Yaw)`, update `SeatMeshYawOffset` when it changes beyond a small threshold (e.g., 0.1f), and call `ApplySeatMeshYawOffset()`.
7. In `ApplySeatMeshYawOffset`, set `SeatMesh` world rotation to `SeatMeshBaseWorldRotation` with yaw += `SeatMeshYawOffset` (pitch/roll preserved).
8. In `OnRep_SeatMeshYawOffset`, call `ApplySeatMeshYawOffset()` so all clients see the rotation.
9. In `DetachSeatMeshToOriginal`, disable follow, reset offset, disable tick, and restore original parent/relative transform (existing behavior).

### WorldEvents
- None. This feature uses direct actor/component state updates and replication inside `AEMRReceptionMachine`.

### Critical Constraints
- Seat rotation updates must be server-authoritative and replicated to clients.
- Only yaw rotation is applied; pitch/roll remain unchanged.
- Seating/interaction logic remains intact (no changes to gameplay flow besides the attachment fallback and seat-follow behavior).
- Seat mesh must restore its original placement on unseat and on actor end play.

### Edge Cases
- `SeatMesh` or `SeatedPlayer` missing: skip updates and avoid crashes.
- Player unseats while follow is active: stop ticking and restore original transform.
- Seat mesh base rotation not cached (no prior attach): guard in `ApplySeatMeshYawOffset`.

### Acceptance Criteria
- While seated, yaw rotation of the player’s body causes the seat mesh to rotate with it; pitch does not affect the seat.
- The seat rotation is visible to other players in multiplayer (replicated).
- The seat mesh does not drift or lag behind the seated player’s body.
- On unseat, the seat mesh returns to its original placement on the reception machine.
- Existing seating/interaction behavior remains unchanged aside from the seat-follow behavior.

---

## Assumptions
<!-- Developer validates during implementation -->
- [ ] Rotating `SeatMesh` independently does not break collision or visuals in the reception machine setup.
- [ ] Replicating a yaw offset on `AEMRReceptionMachine` is sufficient for all clients to see seat rotation.
- [ ] Attaching the seated player to the machine root (when no `SeatAttachComponent` is set) keeps the player in the correct seated location.

---

## Rejected Approaches

### Approach: Attach `SeatMesh` directly to the player mesh
**Tried**: Use `AttachToComponent` with `KeepWorldTransform` to follow player yaw.  
**Failed because**: This can create a cyclic attachment if the player is already attached to `SeatMesh`, and cross-actor component attachments do not guarantee replicated motion for other clients.  
**Lesson**: Use server-driven yaw replication for deterministic multiplayer visibility.

---

## Prototype Validation

### Round 1
**Tested**: Implemented server tick + replicated yaw offset to drive `SeatMesh` rotation while seated.  
**Worked**: The approach is feasible with a small, localized change in `AEMRReceptionMachine`.  
**Failed**: Not compile-tested in this pass.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Chosen solution uses replicated yaw offset and avoids direct component attachment between seat and player.

### Round 2
**Tested**: Added seating attachment fallback to root component and revalidated yaw-offset replication flow.  
**Worked**: Avoids potential cyclic attachment between player and seat mesh while keeping seat rotation server-driven.  
**Failed**: Not compile-tested in this pass.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Clarified attachment fallback to avoid using `SeatMesh` as the player attach parent.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation notes.

### v2
- Added second prototype validation round with attachment fallback clarification.

---

## Blocker
