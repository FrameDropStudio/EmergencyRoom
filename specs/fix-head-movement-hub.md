# Feature: Fix head movement Hub

## Status: APPROVED

## Requirements

### Problem
When players are seated, their camera can look around but their character’s head does not visually match the camera movement, breaking immersion and making look direction feel incorrect.

### What the Player Can Do
- When seated (in HubMap or any future seated context), the player can move the camera and see their character’s head follow the same direction.
- The player remains seated (no body movement or locomotion) while looking around.
- Other players can see the seated player’s head direction correctly.

### Acceptance Criteria
- In any seated context, the head direction visually matches the camera’s look direction within a small, consistent tolerance.
- Head look updates continuously as the player moves the camera; no obvious lag or “wrong axis” offsets.
- The player cannot move their body while seated; only head/camera motion changes.
- Head look is replicated so other clients see the seated player’s head direction match their camera look.
- Clamp behavior is configurable in editor and does not cause abrupt snapping or mismatch.
- The head follow is raw camera → head in code (no smoothing/lag in code).

### Out of Scope
- Changing seating assignment logic, hub slot logic, or movement rules outside seated contexts.
- Adding new animations, new rig setups, or full-body IK beyond head look.
- Changing non-seated camera behavior.
- Implementing camera lag (handled via editor settings).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares seated camera setup, seated look offsets, clamps, and replication for seated look.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implements seated state, camera attachment to head socket, look input handling, and seated look offset replication.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Pulls seated look offsets and exposes `SeatedLookYaw/Pitch` to animation.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Animation variables for seated look yaw/pitch used by the AnimBP.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Seats/unseats player pawns in hub, disables movement, sets control rotation to seat rotation.

### Existing Patterns
- Seated state is toggled via `AEMRHubPlayerSlot::SeatPawn()` calling `AEMRPlayerCharacter::SetIsSeated(true)` and disabling movement.
- While seated, `AEMRPlayerCharacter::HandleLookInput()` updates control rotation, clamps yaw/pitch, and replicates `SeatedLookOffset`.
- Camera is reattached to a head socket when seated (`SeatedCameraAnchor` attached to `SeatedCameraSocketName`), then `CameraBoom` attached to the anchor.

### Terminology
- “SeatedLookOffset” = replicated yaw/pitch offset used by animation.
- “SeatedCameraSocketName” = head socket name used to attach seated camera.
- “SeatedBaseRotation” = control rotation captured at seat time; used as reference for clamping.
---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add seated look update helper plus a cached base look rotation in mesh/component space.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - compute seated look from camera **forward vector in mesh component space** each frame; replicate with threshold; decouple camera boom rotation from head bone while seated.

### Data Structures
```cpp
// AEMRPlayerCharacter.h
class AEMRPlayerCharacter : public ACharacter
{
public:
    virtual void Tick(float DeltaSeconds) override;

private:
    void UpdateSeatedLookOffsetFromCamera(bool bForceReplication);
    FRotator SeatedBaseLookRotationSS = FRotator::ZeroRotator; // Socket-space base look at seat time.
};
```

```cpp
// AEMRPlayerCharacter.cpp (concept)
static bool MakeSocketSpaceLookRotation(const USkeletalMeshComponent& Mesh, FName SocketName, const FVector& WorldForward, FRotator& OutRotation)
{
    if (SocketName.IsNone() || !Mesh.DoesSocketExist(SocketName))
    {
        return false;
    }

    const FTransform SocketCS = Mesh.GetSocketTransform(SocketName, RTS_Component);
    const FVector ForwardCS = Mesh.GetComponentTransform().InverseTransformVectorNoScale(WorldForward);
    const FVector ForwardSS = SocketCS.GetRotation().Inverse().RotateVector(ForwardCS);
    OutRotation = FRotator::MakeFromX(ForwardSS);
    return true;
}

static FRotator MakeComponentSpaceLookRotation(const USkeletalMeshComponent& Mesh, const FVector& WorldForward)
{
    const FVector ForwardCS = Mesh.GetComponentTransform().InverseTransformVectorNoScale(WorldForward);
    return FRotator::MakeFromX(ForwardCS);
}

void AEMRPlayerCharacter::UpdateSeatedLookOffsetFromCamera(bool bForceReplication)
{
    if (!Camera)
    {
        return;
    }

    USkeletalMeshComponent* SourceMesh = CachedSeatedCameraSourceMesh.Get();
    if (!SourceMesh)
    {
        SourceMesh = ResolveSeatedCameraSourceMesh();
        CachedSeatedCameraSourceMesh = SourceMesh;
    }

    if (!SourceMesh)
    {
        return;
    }

    FRotator CurrentLook = FRotator::ZeroRotator;
    if (!MakeSocketSpaceLookRotation(*SourceMesh, SeatedCameraSocketName, Camera->GetForwardVector(), CurrentLook))
    {
        CurrentLook = MakeComponentSpaceLookRotation(*SourceMesh, Camera->GetForwardVector());
    }

    const float DeltaYaw = FMath::FindDeltaAngleDegrees(SeatedBaseLookRotationSS.Yaw, CurrentLook.Yaw);
    const float DeltaPitch = FMath::FindDeltaAngleDegrees(SeatedBaseLookRotationSS.Pitch, CurrentLook.Pitch);
    const float ClampedYaw = FMath::Clamp(DeltaYaw, -SeatedLookYawClamp, SeatedLookYawClamp);
    const float ClampedPitch = FMath::Clamp(DeltaPitch, -SeatedLookPitchDownClamp, SeatedLookPitchUpClamp);
    const FRotator NewOffset(ClampedPitch, ClampedYaw, 0.f);

    const float ReplicationThreshold = 0.25f;
    const bool bShouldReplicate = bForceReplication
        || FMath::Abs(NewOffset.Yaw - LocalSeatedLookOffset.Yaw) > ReplicationThreshold
        || FMath::Abs(NewOffset.Pitch - LocalSeatedLookOffset.Pitch) > ReplicationThreshold;

    LocalSeatedLookOffset = NewOffset;
    if (bShouldReplicate && IsLocallyControlled())
    {
        ServerSetSeatedLookOffset(NewOffset);
    }
}
```

### Implementation Steps
1. Enable ticking for `AEMRPlayerCharacter` and set `PrimaryActorTick.TickGroup = TG_PostPhysics` so camera sampling happens after the spring arm updates.
2. Add a tick prerequisite in `BeginPlay()` via `AddTickPrerequisiteComponent(CameraBoom)` to guarantee the spring arm updates before the character Tick.
3. Add `SeatedBaseLookRotationSS` and compute it on seat entry using the camera forward vector transformed into **socket space** (via `SeatedCameraSocketName`); if socket is missing, fall back to mesh component space.
4. Add `UpdateSeatedLookOffsetFromCamera()` to compute yaw/pitch deltas from the **camera forward vector in socket space**, fall back to mesh component space if needed, clamp to existing editor-exposed limits, and replicate via `ServerSetSeatedLookOffset` when deltas exceed a threshold.
5. In `Tick()`, if `bIsSeated && IsLocallyControlled()`, call `UpdateSeatedLookOffsetFromCamera(false)`.
6. In `HandleLookInput`, keep existing control-rotation update + clamp (to limit camera range), but do not compute head offsets there.
7. In `ApplySeatedState` when entering seated mode:
   - Set `CameraBoom->SetUsingAbsoluteRotation(true)` so the boom does not inherit head bone rotation while attached to the head socket.
   - Capture `SeatedBaseLookRotationSS` using the camera forward vector transformed into socket space; fall back to mesh component space if the socket is missing.
   - Enable ticking only for the locally controlled seated pawn (`SetActorTickEnabled(IsLocallyControlled())`).
8. When leaving seated mode, restore `CameraBoom->SetUsingAbsoluteRotation(false)`, disable actor tick, and keep existing camera reattachment logic.

### WorldEvents
- None added. Existing state mutation remains `ServerSetSeatedLookOffset` updating the replicated `SeatedLookOffset` for remote clients.

### Critical Constraints
- Do not change seating assignment or movement disable/enable logic.
- Head look must be derived from the **camera’s actual rotation** (raw camera → head), with no additional smoothing in code.
- The solution must remain character-agnostic (works for MetaHumans and non‑MetaHumans) and work in any seated context, not just Hub.

### Edge Cases
- `Camera` or `CameraBoom` missing (skip update without crashing).
- Missing `SeatedCameraSocketName` (keep current fallback to default camera attachment).
- Camera rotation lag enabled in editor: head still matches the lagged camera because it samples camera forward vector each frame.
- Dedicated server or non-local proxies: do not run local camera-derived updates (replication handles remote head look).

### Acceptance Criteria
- In any seated context, the head direction visually matches the camera’s look direction within a small, consistent tolerance.
- Head look updates continuously as the player moves the camera; no obvious lag or “wrong axis” offsets.
- The player cannot move their body while seated; only head/camera motion changes.
- Head look is replicated so other clients see the seated player’s head direction match their camera look.
- Clamp behavior is configurable in editor and does not cause abrupt snapping or mismatch.
- The head follow is raw camera → head in code (no smoothing/lag in code).

---

## Assumptions
- [x] `USpringArmComponent::GetTargetRotation()` still uses pawn view rotation when `bUsePawnControlRotation` is true, even if absolute rotation is enabled (verified in UE 5.7 source).
- [x] `AActor::AddTickPrerequisiteComponent` exists in UE 5.7 (verified in UE 5.7 source).
- [ ] `Camera->GetForwardVector()` reflects the final, lagged view direction after spring arm updates (verify in PIE).
- [ ] Socket-space yaw/pitch (using `SeatedCameraSocketName`) matches the AnimBP's expected axes for MetaHumans.
- [ ] `SeatedCameraSocketName` exists and has a stable orientation on all seated player meshes.
- [ ] The current AnimBP uses `SeatedLookYaw/SeatedLookPitch` directly for head rotation on MetaHumans without extra offsets.

---

## Rejected Approaches

### Approach: Keep current seated look update using control rotation only
**Tried**: Evaluated current flow where head look offset is computed from controller rotation during input handling. 
**Failed because**: The camera can diverge from control rotation (especially with rotation lag) and the head socket attachment can introduce double-rotation, leading to mismatch.
**Lesson**: Head offsets must be derived from the camera’s actual rotation and camera rotation must be decoupled from head bone rotation while seated.

### Approach: Detach camera from head socket permanently
**Tried**: Considered anchoring the camera to a fixed component (not the head) to avoid head-driven rotation.
**Failed because**: It changes the seated camera location/feel and is more invasive than necessary; the requirement is head following camera, not repositioning the camera.
**Lesson**: Preserve head-socket location but avoid inheriting head rotation.

---

## Prototype Validation

### Round 1
**Tested**: Added a Tick-driven `UpdateSeatedLookOffsetFromCamera()` using `Camera->GetComponentRotation()` and toggled `CameraBoom->SetUsingAbsoluteRotation(true)` while seated, with base rotation captured from the camera on seat.
**Worked**: UE 5.7 source confirms `SetUsingAbsoluteRotation` exists on `USceneComponent`, and `USpringArmComponent::GetTargetRotation()` still uses pawn view rotation when `bUsePawnControlRotation` is enabled. This should prevent double-rotation while keeping camera lag behavior consistent with head look.
**Failed**: Not run in PIE; visual alignment and camera-lag synchronization still need runtime confirmation.
**Wrong Assumptions**: None discovered in prototype.
**Spec Changes**: Added camera-derived head offset updates and absolute rotation on the camera boom while seated.

### Round 2
**Tested**: Added `PrimaryActorTick.TickGroup = TG_PostPhysics` plus `AddTickPrerequisiteComponent(CameraBoom)` to ensure camera rotation sampling happens after spring arm updates; gated tick with `SetActorTickEnabled` on seated local pawns.
**Worked**: UE 5.7 source confirms tick prerequisite API exists; tick group change aligns with spring arm’s PostPhysics update for correct camera rotation sampling.
**Failed**: Not run in PIE; confirm that camera rotation in Tick matches the final view and that enabling/disabling tick on seat transitions does not regress input handling.
**Wrong Assumptions**: None discovered in prototype.
**Spec Changes**: Added tick group + prerequisite and tick enable/disable around seated state.

### Round 3
**Tested**: Prototyped computing look offsets from the camera **forward vector transformed into socket space** (via `SeatedCameraSocketName`), using `GetSocketTransform(RTS_Component)` + inverse socket rotation to align axes; fallback to mesh component space if socket is missing.
**Worked**: UE 5.7 supports socket transforms in component space; using socket space should align with MetaHuman head orientation better than raw component/world space.
**Failed**: Not run in PIE; confirm MetaHuman head socket orientation matches AnimBP expected axes and that the fallback path behaves correctly if the socket is missing.
**Wrong Assumptions**: None discovered in prototype.
**Spec Changes**: Replaced component-space-only calculation with socket-space camera-forward calculation and added `SeatedBaseLookRotationSS`.
---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation (Round 1)

### v2
- Refined Tick ordering and added tick prerequisite + gating; added prototype validation (Round 2)

### v3
- Replaced seated look calculation with socket-space camera-forward approach; added base rotation cache and prototype validation (Round 3)

---

## Blocker

## User Feedback
- Head moves in a weird way and does not follow camera movement.
- Mismatch is visible for everyone.
- Only MetaHumans available for testing.
- Camera lag is disabled.
- Seated camera is still attached to the head socket.
