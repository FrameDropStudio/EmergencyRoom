# Feature: Fix LookWatch while seated

## Status: APPROVED

## Requirements

### Problem
When a player is seated and uses the watch ability, the arm pose is incorrect, breaking the expected "look at watch" behavior.

### What the Player Can Do
- While seated (reception machine or exam seats), the player can use the watch ability and see a natural, correct arm/watch pose.
- The seated body posture remains intact; only the watch-view motion changes as expected.
- Other players see a believable seated watch-look motion.
- When seated, the watch ability uses a different watch montage than standing.

### Acceptance Criteria
- Using the watch ability while seated plays the seated watch montage.
- Using the watch ability while standing plays the existing watch montage.
- The seated pose stays stable; no arm twisting, snapping, or offsets that make the watch look wrong.
- The watch animation returns cleanly back to the seated idle.
- Standing behavior remains unchanged.
- Head/eyes do not shift toward the watch.
- Watch remains available in all contexts where it is currently available.

### Out of Scope
- New watch features or UI changes
- New seating systems or new seat types
- Changes to watch availability rules

### Open Questions
- None

---

## User Feedback
- We cannot modify `.uasset` files here. Provide manual editor steps or C++ changes.
- Change plan: when seated, use a different watch montage (user will add it in the editor).

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Drives `IsSeated` and `bLookingAtWatch` into the AnimBP each tick.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Exposes seated/watch-related variables to the AnimBP.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleWatch.h` - Declares the watch montage used by the ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleWatch.cpp` - Plays the watch montage and handles input toggles.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Owns seated state and watch toggle state.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares seated flags and watch state accessors.
- `Content/EmergencyRoom/GAS/GameplayAbilities/Player/GA_Player_ToggleWatch.uasset` - GameplayAbility asset that sets the montage properties.
- `Content/EmergencyRoom/Characters/Animations/Player/AM_LookWatch.uasset` - Existing watch montage used while standing.
- `Content/EmergencyRoom/Characters/Animations/Player/AM_LookWatch_Seated.uasset` - New seated watch montage to be created/assigned in editor.

### Existing Patterns
- Seated state is driven by `bIsSeated` on the player and read by the AnimInstance.
- Watch behavior toggles `bLookingAtWatch` and plays a montage on the `UpperBody` slot (per ability logs and the AnimBP graph screenshot).
- Gameplay abilities store their montage references as `EditDefaultsOnly` properties and are configured in their GA assets.

### Terminology
- "Seated" = `bIsSeated` on the player character.
- "UpperBody slot" = montage slot used for the watch animation.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleWatch.h` - Add seated montage property and montage selection helper.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleWatch.cpp` - Select montage based on seated state and use it when playing.
- `Content/EmergencyRoom/GAS/GameplayAbilities/Player/GA_Player_ToggleWatch.uasset` - Assign the new seated montage asset.
- `Content/EmergencyRoom/Characters/Animations/Player/AM_LookWatch_Seated.uasset` - New seated montage asset (created in editor).

### Data Structures
```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleWatch.h

UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch")
TObjectPtr<UAnimMontage> ToggleWatchMontageSeated = nullptr;

UAnimMontage* ResolveToggleWatchMontage(const AEMRPlayerCharacter* PlayerCharacter) const;

TWeakObjectPtr<UAnimMontage> ActiveToggleWatchMontage;
```

### Implementation Steps
1. In `UEMRGameplayAbility_ToggleWatch`, add a new `EditDefaultsOnly` montage property named `ToggleWatchMontageSeated`.
2. Add a private helper `ResolveToggleWatchMontage(const AEMRPlayerCharacter* PlayerCharacter)`:
   - If `PlayerCharacter->IsSeated()` and `ToggleWatchMontageSeated` is valid, return it.
   - Otherwise return `ToggleWatchMontage`.
   - If seated and the seated montage is missing, log a warning and fall back to `ToggleWatchMontage`.
3. Update `ActivateAbility` and `HandleInputPressed` to call `ResolveToggleWatchMontage` and pass the result into `StartWatchMontage`.
4. Update `StartWatchMontage` to accept a `UAnimMontage* MontageToPlay` parameter and use it throughout (IsPlaying, GetPosition, SetPlayRate, Stop, CreatePlayMontage). Store the chosen montage in `ActiveToggleWatchMontage`.
5. Update `HandleWatchMontageCancelled` to check `ActiveToggleWatchMontage` (or both montage properties) when deciding whether to ignore cancellation while the montage is still playing.
6. In the editor, create the seated montage (e.g., `AM_LookWatch_Seated.uasset`) using the same skeleton and slot as the standing watch montage.
7. In `GA_Player_ToggleWatch`, assign `ToggleWatchMontageSeated` to the new seated montage asset.

### WorldEvents
- None (pure ability montage selection; no authoritative state mutation).

### Critical Constraints
- Use the seated montage whenever `IsSeated` is true and the seated montage is set.
- Do not change watch availability rules or the toggle flow.
- Do not add head/eye look-at toward the watch.
- Do not change the AnimBP or seated base pose behavior.

### Edge Cases
- Seated montage missing: log a warning and fall back to `ToggleWatchMontage`.
- Seat state changes mid-montage: continue the currently playing montage; do not switch mid-play.
- Seated montage skeleton mismatch: detect via existing skeleton log checks and warn (same as standing).
- If cancellation logic only checks the standing montage, seated montage cancels may incorrectly end the ability; use `ActiveToggleWatchMontage` to avoid this.

### Acceptance Criteria
- Using the watch ability while seated plays the seated watch montage.
- Using the watch ability while standing plays the existing watch montage.
- The seated pose stays stable; no arm twisting, snapping, or offsets that make the watch look wrong.
- The watch animation returns cleanly back to the seated idle.
- Standing behavior remains unchanged.
- Head/eyes do not shift toward the watch.
- Watch remains available in all contexts where it is currently available.

---

## Assumptions
<!-- Developer validates during implementation -->
- [ ] `GA_Player_ToggleWatch` uses `UEMRGameplayAbility_ToggleWatch` as its class.
- [ ] The seated watch montage uses the same skeleton as the player mesh.
- [ ] The seated watch montage uses the same slot (`UpperBody`) as the standing montage.
- [ ] The ability should fall back to the standing montage when the seated montage is unset.

---

## Rejected Approaches

### Approach: Blend standing upper-body pose in AnimBP
**Tried**: Considered fixing pose via AnimBP blending while keeping the same montage.
**Failed because**: New requirement is to use a distinct seated montage while seated.
**Lesson**: Choose montage per state instead of modifying the AnimGraph.

### Approach: Disable watch while seated
**Tried**: Considered blocking the ability in seated state.
**Failed because**: Explicitly out of scope and contradicts acceptance criteria.
**Lesson**: Must preserve availability and fix animation via montage selection instead.

---

## Prototype Validation

### Round 1
**Tested**: Temporary AnimBP blend predicate (`IsSeated && bLookingAtWatch`).
**Worked**: Inputs are available each tick in `UEMRPlayerAnimInstance`.
**Failed**: No runtime validation (editor unavailable).
**Wrong Assumptions**: None.
**Spec Changes**: Superseded by later plan to use a seated montage.

### Round 2
**Tested**: Temporary BlueprintPure helper for combined seated+watch predicate.
**Worked**: Predicate is safe to compute locally.
**Failed**: No runtime validation (editor unavailable).
**Wrong Assumptions**: None.
**Spec Changes**: Superseded by later plan to use a seated montage.

### Round 3
**Tested**: Prototyped adding `ToggleWatchMontageSeated` and a montage resolver in `UEMRGameplayAbility_ToggleWatch`, then routed `StartWatchMontage` through the resolved montage.
**Worked**: C++ changes are localized to the ability and reuse existing montage flow.
**Failed**: No compile/run validation (editor unavailable).
**Wrong Assumptions**: None.
**Spec Changes**: Updated Technical Specs to select montage by seated state.

### Round 4
**Tested**: Prototyped fallback behavior when the seated montage is missing (log + use default montage).
**Worked**: Keeps ability functional and consistent with current flow.
**Failed**: No runtime validation (editor unavailable).
**Wrong Assumptions**: None.
**Spec Changes**: Added fallback behavior to Edge Cases and Implementation Steps.

---

## Changelog

### v0
- Initial draft

### v1
- Added AnimBP blending plan (later superseded).

### v2
- Added montage slot assumptions and validation notes.

### v3
- Added user feedback constraints for manual editor changes.

### v4
- Switched to seated montage selection in the ability; updated specs and edge cases.

### v5
- Added active montage tracking and cancellation handling updates.

---

## Blocker
