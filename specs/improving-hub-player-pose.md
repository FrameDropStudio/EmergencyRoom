# Feature: Improving Hub player pose

## Status: APPROVED

## Requirements

### Problem
When players are seated, the camera stays at capsule height instead of head height, so the view feels too high and disconnected from the seated pose.

### What the Player Can Do
- When seated, the player’s camera stays at a natural head height that matches the seated pose.
- While seated, the player can look around; the head (and appropriate upper-body parts) follow the look direction within realistic limits.
- While seated, the rest of the body remains in a seated pose without being dragged by camera movement.
- Other players can see the seated player’s head rotation.
- When not seated, the player experience and camera behavior remain unchanged.

### Acceptance Criteria
- Entering a seated state results in a seated view where the camera aligns with the character’s head height.
- Looking around while seated visibly affects the head/upper body only, not the entire body.
- Head rotation is clamped to realistic limits (no full 360 rotation).
- Seated look behavior applies anywhere `bIsSeated` is true (not just in Hub).
- Standing/walking behavior remains identical to current behavior when `bIsSeated` is false.

### Out of Scope
- New seated animations or new assets.
- Changes to seat assignment logic or player spawning.
- Changes to non-seated camera behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Defines camera boom, camera attachment, and look/move input handling; seated state gates movement.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares `bIsSeated` and exposed accessors.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Reads `IsSeated` from the character for AnimBP logic.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Sets `bIsSeated` on seat/unseat during Hub assignment.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Exposes `IsSeated` to animation graph.

### Existing Patterns
- Seated state already drives animation via `IsSeated` in the AnimInstance.
- Movement is already disabled when seated via `HandleMoveInput` early return.

### Terminology
- “Seated” = `bIsSeated` on `AEMRPlayerCharacter`.
- “Hub” = HubMap run phase where seating is assigned by `AEMRHubPlayerSlot`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Add seated camera anchor config, look clamp config, replicated seated look offset, and RPCs/accessors.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implement seated camera attachment, look clamping, replication updates, and rotation behavior overrides.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Add seated look yaw/pitch variables for AnimBP.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Populate seated look yaw/pitch from the character each tick.
- `Content/EmergencyRoom/Characters/Player/ABP_*Player*.uasset` - Update AnimBP to apply seated head/upper-body look offsets when seated (exact asset name to verify in editor).
- `Content/EmergencyRoom/Characters/Player/BP_PlayerCharacter*.uasset` - Ensure the player mesh uses the updated AnimBP (verify in editor).

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UCLASS()
class AEMRPlayerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "EMR|View")
    FRotator GetSeatedLookOffset() const;

    UFUNCTION(Server, Unreliable)
    void ServerSetSeatedLookOffset(FRotator NewOffset);

protected:
    UFUNCTION()
    void OnRep_IsSeated(bool bWasSeated);

    UFUNCTION()
    void OnRep_SeatedLookOffset();

private:
    UPROPERTY(ReplicatedUsing = OnRep_IsSeated, BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsSeated = false;

    // Yaw/Pitch offset relative to seated forward; replicated for other clients.
    UPROPERTY(ReplicatedUsing = OnRep_SeatedLookOffset)
    FRotator SeatedLookOffset = FRotator::ZeroRotator;

    UPROPERTY(VisibleAnywhere, Category = "EMR|View")
    TObjectPtr<USceneComponent> SeatedCameraAnchor = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
    FName SeatedCameraSocketName = TEXT("head");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
    FVector SeatedCameraOffset = FVector::ZeroVector;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|View", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float SeatedLookYawClamp = 60.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|View", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float SeatedLookPitchUpClamp = 30.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|View", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float SeatedLookPitchDownClamp = 30.f;

    UPROPERTY(Transient)
    TWeakObjectPtr<USceneComponent> DefaultCameraParent;

    UPROPERTY(Transient)
    FName DefaultCameraSocketName = NAME_None;

    UPROPERTY(Transient)
    FTransform DefaultCameraRelativeTransform;

    FRotator SeatedBaseRotation = FRotator::ZeroRotator;
    FRotator LocalSeatedLookOffset = FRotator::ZeroRotator;
};
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h
UCLASS()
class LOD_API UEMRPlayerAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, Category = "EMR|Locomotion")
    float SeatedLookYaw = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Locomotion")
    float SeatedLookPitch = 0.f;
};
```

### Implementation Steps
1. Add `SeatedCameraAnchor` component (attached to mesh) and seated view configuration fields in `AEMRPlayerCharacter`. Cache default camera boom attachment data in `BeginPlay`.
2. Change `bIsSeated` to `ReplicatedUsing=OnRep_IsSeated` and implement `OnRep_IsSeated` to call a shared `ApplySeatedState` helper that:
   - Attaches `SeatedCameraAnchor` to `GetMesh()` at `SeatedCameraSocketName` and applies `SeatedCameraOffset`.
   - Attaches `CameraBoom` to `SeatedCameraAnchor` when seated, otherwise restores the cached default attachment.
   - Forces `CharacterMovement->bUseControllerDesiredRotation = false` while seated, and restores normal behavior when unseated (respecting Hub/non-Hub rules).
3. Add `SeatedLookOffset` to `GetLifetimeReplicatedProps`, and reset `SeatedLookOffset`/`LocalSeatedLookOffset` to zero on unseat.
4. In `HandleLookInput`, if `bIsSeated`:
   - Use the input delta to compute a new control rotation.
   - Clamp yaw/pitch relative to `SeatedBaseRotation` using `SeatedLookYawClamp`, `SeatedLookPitchUpClamp`, and `SeatedLookPitchDownClamp`.
   - Set the clamped control rotation on the controller so camera rotation is also clamped.
   - Update `LocalSeatedLookOffset` and call `ServerSetSeatedLookOffset` for replication.
   - Skip the non-seated AddControllerYaw/Pitch path.
5. Implement `GetSeatedLookOffset` to return `LocalSeatedLookOffset` for locally controlled players and `SeatedLookOffset` for simulated proxies.
6. In `UEMRPlayerAnimInstance::NativeUpdateAnimation`, if `PlayerCharacter` is seated, read `GetSeatedLookOffset()` and set `SeatedLookYaw/SeatedLookPitch` for the AnimBP.
7. Update the player AnimBP:
   - Use `IsSeated` to gate a “Seated Look” layer.
   - Apply `SeatedLookYaw/SeatedLookPitch` to head/neck (and optionally upper spine) using a `Layered blend per bone` + `Transform (Modify) Bone` or AimOffset node chain.
   - Ensure only upper body/neck/head is affected so the seated pose remains stable.
8. Verify in `BP_PlayerCharacter` that the AnimBP is the updated one.

### WorldEvents
- No new GameplayMessageSubsystem or WorldEvents. All state changes are local/replicated properties on `AEMRPlayerCharacter`.

### Critical Constraints
- Do not change non-seated camera behavior or movement behavior.
- While seated, camera rotation must be clamped to realistic limits.
- Head/upper-body rotation must replicate to other clients without rotating the whole body.
- Seated camera must follow the head bone/socket position without moving the capsule.
- Avoid hard-coded asset references; use editable socket name and offsets under the `EMR` category.

### Edge Cases
- If `SeatedCameraSocketName` is missing on the mesh, log a warning and fall back to the default camera attachment.
- If no controller is available (unpossessed or pending), skip seated look updates.
- If a client loses/changes possession while seated, OnRep should restore camera attachment safely.
- If the seated look offset changes only slightly each frame, optionally threshold RPC updates to reduce bandwidth.

### Acceptance Criteria
- Entering a seated state results in a seated view where the camera aligns with the character’s head height.
- Looking around while seated visibly affects the head/upper body only, not the entire body.
- Head rotation is clamped to realistic limits (no full 360 rotation).
- Seated look behavior applies anywhere `bIsSeated` is true (not just in Hub).
- Standing/walking behavior remains identical to current behavior when `bIsSeated` is false.

---

## Assumptions
- [ ] The player skeletal mesh has a head (or neck) socket/bone suitable for attaching the seated camera anchor.
- [ ] The player AnimBP is editable and can be updated to use `SeatedLookYaw/SeatedLookPitch` for upper-body/head rotation.
- [ ] `bIsSeated` is set only via server flow and is already replicated for all seated use cases.

---

## Rejected Approaches

### Approach: Lower the capsule or move the root while seated
**Tried**: Considered adjusting capsule height or moving the actor root when seated.
**Failed because**: This would affect collision, networking, and non-seated movement; it also conflicts with the seated mesh animation.
**Lesson**: Keep collision and root stable; move only the camera and head pose.

### Approach: Rotate the whole character with camera input while seated
**Tried**: Allowing `bUseControllerDesiredRotation` so yaw rotates the body.
**Failed because**: Violates “head only” behavior and moves the seated pose.
**Lesson**: Seat view rotation must be localized to head/upper body.

---

## Prototype Validation

### Round 1
**Tested**: UE 5.7 header validation for socket attachment and transform queries (`USceneComponent::AttachToComponent`, `USkinnedMeshComponent::DoesSocketExist`, `GetSocketTransform`).
**Worked**: APIs are available for attaching camera components to mesh sockets and fetching socket transforms; clamped control rotation can be set on the controller.
**Failed**: No runtime validation performed in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added explicit camera anchor component and fallback behavior if socket is missing.

### Round 2
**Tested**: Re-checked existing Hub rotation behavior (`UpdateHubRotationBehavior`) and movement gating to ensure seated override won’t re-enable body rotation.
**Worked**: Hub path already disables controller-driven body rotation; seated override can safely force it off regardless of run phase.
**Failed**: No runtime validation performed in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Explicitly reset look offsets on unseat and document replication in implementation steps.

### Round 3
**Tested**: Temporary C++ changes to attach the camera boom to a head socket (`AttachToComponent` + `DoesSocketExist`) using the existing player mesh and spring arm components.
**Worked**: The required engine APIs are available and compatible with existing includes in `EMRPlayerCharacter.cpp`.
**Failed**: No runtime validation performed in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: None.

### Round 4
**Tested**: Temporary C++ changes to clamp seated yaw/pitch via controller control rotation using `FindDeltaAngleDegrees` and `SetControlRotation`.
**Worked**: Clamping math and controller APIs are available in UE 5.7 with current includes.
**Failed**: No runtime validation performed in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: None.

---

## Changelog

### v3
- Added prototype validation round for seated look clamping logic.

### v2
- Cleared blocker after confirming editor-side asset edits will be performed externally.
- Added prototype validation round for camera boom attachment to head socket.

### v1
- Refined seated look replication flow and clarified unseat reset behavior.
- Added replication and bandwidth considerations to implementation steps.

### v0
- Initial draft with Technical Specs for seated camera anchoring and replicated head look.

---

## Blocker
