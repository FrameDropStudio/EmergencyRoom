# Feature: Attach camera to socket

## Status: APPROVED

## Requirements

### Problem
Players can sit down, and the character mesh moves, but the camera does not follow the seated mesh/socket, causing the view to feel disconnected from the seated pose.

### What the Player Can Do
- When the player sits, the camera smoothly attaches to a socket on the character’s mesh and follows it.
- The camera continues to follow the seated mesh position while seated, even as the mesh moves.
- The feature supports characters with multiple skeletal meshes by allowing the correct mesh to be selected for the socket.
- The behavior works for both host and clients every time a player sits during gameplay.
- When the player is no longer seated, the camera smoothly returns to its normal (non-seated) behavior.

### Acceptance Criteria
- When `IsSeated` becomes true, the camera attaches to `headSocket` on the selected skeletal mesh and follows it.
- The transition to seated camera is smoothed over a duration configurable in the editor.
- When `IsSeated` becomes false, the camera detaches and returns to its normal attachment behavior, with smoothing.
- The mesh used to resolve the socket can be selected in the editor.
- If the selected mesh is missing or the socket doesn’t exist, the camera makes no changes and stays in its current setup.
- The behavior functions correctly for host and clients during repeated sit/stand cycles.

### Out of Scope
- Creating or animating the seated pose itself.
- Adding new camera effects (FOV changes, zoom, shake) during seating.
- Changing how seating is triggered.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Defines `bIsSeated`, `SetIsSeated`, and camera components.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Creates `CameraBoom` and `Camera`, and replicates `bIsSeated`.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageSeat.cpp` - Sets `IsSeated` true when a player sits via triage seat ability.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Seats/unseats players in hub and toggles `IsSeated`.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Reads `IsSeated` to drive animation state.

### Existing Patterns
- Seating toggles are set in gameplay ability and hub slot logic, then replicated via `bIsSeated`.
- Camera setup currently uses `CameraBoom` (spring arm) attached to root and `Camera` attached to boom.

### Terminology
- “Seated” = `bIsSeated` on `AEMRPlayerCharacter`.
- “Triage seat” = gameplay ability-driven seating flow.
- “Hub slot” = server-authoritative seating in hub.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Add seated camera configuration, OnRep hook, and camera transition state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implement camera transition, attach/detach behavior, and local-only handling.

### Data Structures
```cpp
// EMRPlayerCharacter.h
virtual void Tick(float DeltaSeconds) override;

UFUNCTION()
void OnRep_IsSeated();

UPROPERTY(ReplicatedUsing = "OnRep_IsSeated", VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
bool bIsSeated = false;

UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
TObjectPtr<USkeletalMeshComponent> SeatedCameraMesh = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
FName SeatedCameraSocketName = TEXT("headSocket");

UPROPERTY(EditDefaultsOnly, Category = "EMR|View", meta = (ClampMin = "0.0", UIMin = "0.0", UIMax = "2.0"))
float SeatedCameraBlendDuration = 0.25f;

UPROPERTY()
FTransform DefaultCameraBoomRelativeTransform;

UPROPERTY()
FTransform CameraTransitionStartWorld;

UPROPERTY()
FTransform CameraTransitionTargetWorld;

UPROPERTY()
float CameraTransitionElapsed = 0.f;

UPROPERTY()
bool bCameraTransitionActive = false;

UPROPERTY()
bool bCameraTransitionToSeated = false;

UPROPERTY()
bool bCameraAttachedToSeat = false;

USkeletalMeshComponent* ResolveSeatedCameraMesh() const;
bool CanUseSeatedCameraSocket(const USkeletalMeshComponent* Mesh) const;
void HandleSeatedCameraStateChanged();
void StartCameraTransition(bool bToSeated);
void UpdateCameraTransition(float DeltaSeconds);
void FinishCameraTransition();
FTransform GetDefaultCameraBoomWorldTransform() const;
void CacheDefaultCameraBoomTransform();
```

### Implementation Steps
1. Update `bIsSeated` to `ReplicatedUsing = OnRep_IsSeated` and implement `OnRep_IsSeated()` to call `HandleSeatedCameraStateChanged()`.
2. Add editor-exposed fields on `AEMRPlayerCharacter`:
   - `SeatedCameraMesh` (SkeletalMeshComponent reference to target MetaHuman mesh)
   - `SeatedCameraSocketName` (default `headSocket`)
   - `SeatedCameraBlendDuration` (seconds)
3. Cache the default camera boom relative transform on `BeginPlay()` and `PawnClientRestart()` using `CacheDefaultCameraBoomTransform()`.
4. Enable ticking only during transitions (set `PrimaryActorTick.bCanEverTick = true` in constructor, then `SetActorTickEnabled(false)` until needed).
5. In `SetIsSeated()` and `OnRep_IsSeated()`, call `HandleSeatedCameraStateChanged()` which:
   - Early-outs unless `IsLocallyControlled()`
   - Skips if already attached to the desired state and no transition is active
   - Starts a transition to seated or unseated state.
6. `StartCameraTransition(true)`:
   - Resolve `SeatedCameraMesh`; if null or `SeatedCameraSocketName` missing, return without changing the camera.
   - Detach `CameraBoom` (keep world), set transition start/target, and enable tick.
7. `UpdateCameraTransition(DeltaSeconds)`:
   - Lerp location and slerp rotation from start to target over `SeatedCameraBlendDuration`.
   - On completion, call `FinishCameraTransition()`.
8. `FinishCameraTransition()`:
   - If seated: attach `CameraBoom` to `SeatedCameraMesh` at `SeatedCameraSocketName` with `SnapToTargetNotIncludingScale`; set `bCameraAttachedToSeat = true`.
   - If unseated: attach `CameraBoom` back to root with `KeepWorldTransform` and apply `DefaultCameraBoomRelativeTransform`; set `bCameraAttachedToSeat = false`.

### WorldEvents
- None. This feature only adjusts the local camera based on replicated `bIsSeated`.

### Critical Constraints
- Camera changes must execute only on locally controlled pawns.
- If `SeatedCameraMesh` is null or the socket doesn’t exist, do nothing.
- Use editor-configurable socket name and blend duration.

### Edge Cases
- Seat state toggles while a transition is already running (restart transition from current camera transform).
- `OnRep_IsSeated` fires after a local `SetIsSeated` call (guard prevents redundant transitions).
- `SeatedCameraBlendDuration` set to 0 (snap immediately and attach).
- `bIsSeated` true on BeginPlay (ensure camera transitions after `CacheDefaultCameraBoomTransform`).
- Missing `SeatedCameraMesh` or missing socket (no camera change).
- Non-locally controlled pawns (skip camera updates).

### Acceptance Criteria
- When `IsSeated` becomes true, the camera smoothly transitions to `headSocket` on the selected mesh and then attaches.
- When `IsSeated` becomes false, the camera smoothly returns to its default attachment and follows the character as before.
- The mesh used to resolve the socket can be set in the editor.
- The transition duration is adjustable in the editor.
- If mesh/socket is missing, the camera remains unchanged.
- Works for host and clients during repeated seat/stand cycles.

---

## Assumptions
- [x] `AEMRPlayerCharacter` uses `CameraBoom` attached to the root and `Camera` attached to `CameraBoom`.
- [ ] `TObjectPtr<USkeletalMeshComponent>` can be assigned to the desired MetaHuman mesh component in the player blueprint.
- [ ] Tick-based interpolation with `SetActorTickEnabled` is acceptable for the camera blend behavior.

---

## Rejected Approaches
- **Approach: Spring arm camera lag as blend**  
  **Tried**: Considered using `bEnableCameraLag`/`CameraLagSpeed` on `CameraBoom` for smoothing.  
  **Failed because**: The requested blend is a designer-controlled duration; lag speed is exponential and not a direct duration.  
  **Lesson**: Use explicit time-based interpolation for predictable designer control.

---

## Prototype Validation
### Round 1
**Tested**: Added camera transition helpers and attach/detach flow in `AEMRPlayerCharacter` (tick-based lerp/slerp, attach to socket on completion).  
**Worked**: The approach fits existing component layout and keeps camera changes local-only.  
**Failed**: No runtime compile/run validation in this pass.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: Confirmed tick-based transition + attach-on-complete as the primary plan.

### Round 2
**Tested**: Added guard to avoid redundant transitions when `bIsSeated` already matches current camera attachment state.  
**Worked**: Simplifies repeated `OnRep_IsSeated` / local calls while keeping transitions responsive.  
**Failed**: No runtime compile/run validation in this pass.  
**Wrong Assumptions**: None identified yet.  
**Spec Changes**: Clarified guard in `HandleSeatedCameraStateChanged()`.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs for seated camera attach + smoothing behavior.

### v2
- Added redundant-transition guard for seated camera state changes.

---

## Blocker
