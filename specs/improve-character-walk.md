# Feature: Improve Character Walk

## Status: APPROVED

## Requirements

### Problem
When the player moves in different directions, locomotion visuals do not reflect that direction, so movement feels unnatural and unclear.

### What the Player Can Do
The player can move forward, backward, and sideways and see locomotion that matches that movement direction.
The player can transition naturally between idle, walking, and running based on movement speed.
When the player stops moving, locomotion returns to idle behavior.

### Acceptance Criteria
- While moving, direction-aware locomotion can distinguish forward, backward, and lateral movement.
- Locomotion supports idle/walk/run blending using speed and movement direction.
- Direction output is stable and usable for animation blending across the full directional range.
- Animation-driving locomotion values are available to animation blueprint logic for blend setup.
- Existing non-locomotion character behaviors (for example seated/watch behaviors) remain intact.

### Out of Scope
- Creating or tuning the blend space asset itself.
- Reauthoring animation assets.
- Redesigning movement mechanics, speeds, or input mappings.
- Changing seated-specific animation behavior beyond preventing regressions.

### Open Questions (if any)
- None identified from the current request.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Defines animation-facing locomotion variables exposed to Blueprint.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Updates `GroundSpeed`, `IsMoving`, and runtime locomotion animation state.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares player input handlers and character-side movement state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implements `HandleMoveInput` and input bindings.

### Existing Patterns
- Locomotion values are computed in `NativeUpdateAnimation` and exposed via `UPROPERTY(BlueprintReadOnly, Category = "Locomotion")`.
- Ground speed uses XY velocity (`VSizeXY`) in AnimInstance.
- Player move input is read as a `FVector2D` and mapped in `HandleMoveInput` (`X` right/left, `Y` forward/back).

### Terminology
- `GroundSpeed`: horizontal movement speed used for locomotion blending.
- `Direction`: signed locomotion angle for blendspace X axis.
- `HandleMoveInput`: player movement input handler.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h`
  - Keep `Direction` as Blueprint-readable locomotion variable.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp`
  - Compute `Direction` from cached raw move axis for deterministic left/right signs.
  - Keep velocity fallback path when no input axis is available.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
  - Add cached move-axis state and a getter for AnimInstance access.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
  - Cache `InputValue` each move callback and bind `MoveInputAction` `Completed` to clear/rewrite axis on release.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(BlueprintPure, Category = "EMR|Movement")
FVector2D GetLastMoveInputAxis() const { return LastMoveInputAxis; }

UPROPERTY(Transient)
FVector2D LastMoveInputAxis = FVector2D::ZeroVector;
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
EnhancedInputComponent->BindAction(MoveInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMoveInput);
EnhancedInputComponent->BindAction(MoveInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleMoveInput);

void AEMRPlayerCharacter::HandleMoveInput(const FInputActionValue& InputActionValue)
{
    const FVector2D InputValue = InputActionValue.Get<FVector2D>();
    LastMoveInputAxis = InputValue;
    ...
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp (NativeUpdateAnimation)
const FVector2D InputAxis = PlayerCharacter->GetLastMoveInputAxis();
if (!InputAxis.IsNearlyZero())
{
    Direction = FMath::UnwindDegrees(FMath::RadiansToDegrees(FMath::Atan2(InputAxis.X, InputAxis.Y)));
}
else
{
    // Existing fallback for short deceleration and non-local display paths.
    FVector DirectionSource = FVector::ZeroVector;
    if (CharacterMovementComponent && GroundSpeed > 3.f)
    {
        DirectionSource = CharacterMovementComponent->Velocity.GetSafeNormal2D();
    }
    ... // convert with reference yaw projection and atan2(Right, Forward)
}
```

### Implementation Steps
1. Keep `Direction` property in `UEMRPlayerAnimInstance` as Blueprint readable (`Locomotion` category).
2. Add `LastMoveInputAxis` cached member on `AEMRPlayerCharacter` plus getter.
3. In `SetupPlayerInputComponent`, bind `MoveInputAction` for both `Triggered` and `Completed` to `HandleMoveInput`.
4. In `HandleMoveInput`, store the current `InputValue` into `LastMoveInputAxis` before movement checks.
5. Preserve seated behavior (seated players should not apply movement input).
6. In `NativeUpdateAnimation`, compute `Direction` from cached axis using `atan2(InputAxis.X, InputAxis.Y)` and `UnwindDegrees`.
7. If cached input axis is nearly zero, preserve the existing velocity fallback computation to avoid snap while decelerating.
8. Keep all seated/watch and existing locomotion logic unchanged.

### WorldEvents
- None. Local animation presentation only; no authoritative gameplay state changes and no replication changes.

### Critical Constraints
- No gameplay authority/replication mutation for this feature.
- Preserve existing seated/watch behavior.
- Preserve existing `GroundSpeed`, `IsMoving`, and `IsFalling` behavior.
- `Direction` must remain Blueprint-accessible and constrained to `-180..180`.

### Edge Cases
- `PlayerCharacter == nullptr`: `Direction = 0.f`.
- Near-zero cached input axis and near-zero velocity: `Direction = 0.f`.
- Input release must clear/update cached axis via `Completed` binding.
- If locally controlled controller is unavailable for fallback projection, fallback to actor yaw.

### Acceptance Criteria
- Pure right/left inputs drive opposite signs reliably (`+90` for right, `-90` for left) in the blendspace direction axis.
- Diagonal and forward/backward inputs map as expected across `-180..180`.
- Existing seated/watch and non-locomotion behavior is unchanged.
- `Direction` stays Blueprint-readable and bounded.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `Direction` property and constructor initialization already compile in the current code.
- [x] Raw move axis from `HandleMoveInput` (`X` right, `Y` forward) matches desired blendspace direction semantics.
- [x] Caching `InputValue` in character and reading it from anim instance compiles cleanly.
- [ ] `ETriggerEvent::Completed` reliably arrives for the current Move input action configuration in runtime play.
- [ ] Existing blendspace sample placement at `-90` and `+90` is correct in asset data.

## Prototype Validation

### Round 1
**Tested**: Added temporary `Direction` UPROPERTY and computed it from `GetLastMovementInputVector()` converted to actor-local space (`atan2` -> degrees -> `UnwindDegrees`) in `NativeUpdateAnimation`.
**Worked**: Prototype compiled successfully; required APIs and math path are valid in current code.
**Failed**: No compile/runtime failure during prototype.
**Wrong Assumptions**: None identified in this round.
**Spec Changes**: Locked in input-vector-based direction calculation and explicit `-180..180` output guarantee.

### Round 2
**Tested**: Added temporary deceleration continuity fallback: when no input but still moving, use normalized XY velocity as direction source.
**Worked**: Prototype compiled successfully; fallback path is feasible with existing class members and includes.
**Failed**: No compile-time failure.
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Updated direction algorithm to include controlled velocity fallback for smoother transitions.

### Round 3
**Tested**: Replaced actor-transform-local direction conversion with controller-yaw reference vectors and dot-product projection.
**Worked**: Prototype compiled successfully and keeps signed angle generation path unchanged (`atan2` + `UnwindDegrees`).
**Failed**: No compile-time failure.
**Wrong Assumptions**: Actor-transform-local direction is not always aligned with movement-input frame for this gameplay setup.
**Spec Changes**: Updated direction angle reference to controller yaw (with actor-yaw fallback).

### Round 4
**Tested**: Added final local/remote-safe variant: use controller yaw when locally controlled, otherwise actor yaw.
**Worked**: Prototype compiled successfully and keeps behavior defined for non-local characters.
**Failed**: No compile-time failure.
**Wrong Assumptions**: None beyond Round 3.
**Spec Changes**: Finalized dual-path yaw reference logic.

### Round 5
**Tested**: Prototyped cached raw move-axis approach (`LastMoveInputAxis`) in `AEMRPlayerCharacter`, bound Move `Completed` event, and used axis-driven angle in `UEMRPlayerAnimInstance`.
**Worked**: Prototype compiled successfully across `EMRPlayerCharacter` and `EMRPlayerAnimInstance`.
**Failed**: Runtime behavior not validated yet (compile validation only).
**Wrong Assumptions**: None invalidated in compile phase.
**Spec Changes**: Switched primary direction source to cached raw input axis; kept velocity fallback path for no-input frames.

## Rejected Approaches

### Approach: Velocity-only Direction (`CalculateDirection` style)
**Tried**: Considered deriving direction exclusively from velocity.
**Failed because**: Requirement is movement-input-based and velocity-only can lag intent.
**Lesson**: Input intent should drive direction.

### Approach: Input-only with immediate zero on release
**Tried**: Considered forcing `Direction = 0` immediately whenever input is zero.
**Failed because**: Creates avoidable snap risk during short deceleration frames while `GroundSpeed` remains non-zero.
**Lesson**: Keep a short moving-state fallback.

### Approach: Actor-transform local basis for direction sign
**Tried**: Converted world input direction with `InverseTransformVectorNoScale` against actor transform.
**Failed because**: Runtime feedback showed left/right sign divergence in this setup.
**Lesson**: Avoid actor-transform as primary sign reference here.

### Approach: Controller-yaw projected world input as sole source
**Tried**: Projected world direction onto controller-yaw forward/right basis.
**Failed because**: Runtime feedback still reported a pure-left edge case.
**Lesson**: Use direct raw move-axis intent as primary source to remove frame/reference ambiguity.

## Changelog
- v0.1 (Architect Pass 1)
  - Added initial Technical Specs for `Direction` variable.
- v0.2 (Architect Pass 2)
  - Added deceleration continuity fallback.
- v0.3 (Architect Re-pass after user feedback)
  - Switched to controller-yaw reference projection.
- v0.4 (Architect Re-pass after left-only edge case)
  - Switched primary direction source to cached raw move axis from `HandleMoveInput`.
  - Added Round 5 prototype validation and updated assumptions/edge cases.

## User Feedback
- Left and right strafing both drive the blendspace toward the right side in runtime.
- After controller-yaw mapping revision, all directions work except pure left, which still resolves to right-side animation.
