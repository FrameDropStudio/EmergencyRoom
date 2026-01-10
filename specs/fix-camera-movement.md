# Feature: Fix camera movement

## Status: APPROVED

## Requirements

### Problem
When the player is seated, looking around should be limited to a fixed yaw/pitch range without jitter at the limits, while preserving existing head movement behavior.

### What the Player Can Do
- The player can look around while seated, but only within a defined yaw and pitch range.
- When the player reaches the maximum yaw or pitch, the camera stops smoothly and stays stable even if the player keeps pushing the input.
- When the player is seated, the clamp is applied relative to the camera facing direction at the moment the player sits.
- When the player is not seated, camera behavior remains unchanged.

### Acceptance Criteria
- While seated, camera yaw is clamped to a fixed left/right range and pitch is clamped to fixed up/down ranges, relative to the camera facing direction when the player sits.
- Pushing the camera against a clamp limit does not cause visible jitter or oscillation.
- Leaving the seated state restores normal, unclamped camera look.
- Existing head movement behavior is preserved (no regressions in seated look motion aside from clamping).

### Out of Scope
- Changing how players become seated or unseated.
- Adjusting seat placement, animations, or UI behavior.
- Redesigning the overall camera system.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h - Declares seated state, camera components, clamp values, and look handling entry point.
- Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp - Implements HandleLookInput, seated camera attachment, and current clamp logic.
- Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp - Sets control rotation and toggles bIsSeated when a player is seated in hub slots.
- Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageSeat.cpp - Seats player for triage without toggling bIsSeated (possible scope decision).
- Source/LOD/Private/Characters/Player/EMRPlayerController.cpp - Unseats player on triage widget deactivation (needs to clear seated state).

### Existing Patterns
- Look input uses Enhanced Input and applies sensitivity/inversion from UEMRGameUserSettings.
- Seated camera is attached to a SeatedCameraAnchor, and a SeatedBaseRotation is captured when seating begins.
- Triage widget deactivation currently detaches the player and restores movement locally (no seated flag toggled).

### Terminology
- "Seated" = bIsSeated true on AEMRPlayerCharacter.
- "Hub Player Slot" = seating system that sets control rotation and bIsSeated.
- "SeatedCameraAnchor" = mesh-attached component used to position the camera when seated.

---

## Technical Specs

### Affected Files
- Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
- Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
- Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_TriageSeat.cpp
- Source/LOD/Private/Characters/Player/EMRPlayerController.cpp

### Data Structures
Add a server RPC on the player character to synchronize seated state from client-only flows (triage UI):
```cpp
UFUNCTION(Server, Reliable)
void ServerSetIsSeated(bool bInIsSeated);
```

```cpp
void AEMRPlayerCharacter::ServerSetIsSeated_Implementation(bool bInIsSeated);
```

### Implementation Steps
1. EMRPlayerCharacter seated look clamp:
   - On entering seated state (`ApplySeatedState` when `bNowSeated` is true and `bWasSeated` is false), cache a `SeatedBaseRotation` from the current control rotation (or camera rotation if controller is unavailable) before any seated camera attachment changes. This ensures the base is set for replicated `OnRep_IsSeated` flows.
   - In `HandleLookInput`, compute a desired rotation by adding input deltas to the current control rotation, normalize yaw/pitch, compute delta from `SeatedBaseRotation` using `FindDeltaAngleDegrees`, then clamp yaw to `[-SeatedLookYawClamp, +SeatedLookYawClamp]` and pitch to `[-SeatedLookPitchDownClamp, +SeatedLookPitchUpClamp]`.
   - Apply the clamped rotation directly via `CachedPlayerController->SetControlRotation` and do not call `AddControllerYawInput` / `AddControllerPitchInput` while seated.
   - Leave non-seated behavior unchanged.
   - `SeatedBaseRotation` defines the reference frame for clamping (camera facing direction at sit time).
2. Triage seating should set seated state:
   - In `EMRGameplayAbility_TriageSeat::ActivateAbility`, after seating/attachment, call `PlayerCharacter->SetIsSeated(true)`.
   - If `!PlayerCharacter->HasAuthority()`, also call `PlayerCharacter->ServerSetIsSeated(true)` to keep server authority in sync.
3. Triage unseat should clear seated state:
   - In `AEMRPlayerController::ShowTriageWidget`, inside the `OnTriageWidgetDeactivated` lambda, call `PlayerCharacter->SetIsSeated(false)` after detaching and restoring movement.
   - If `!PlayerCharacter->HasAuthority()`, also call `PlayerCharacter->ServerSetIsSeated(false)`.
4. Keep seated camera attachment and head movement paths intact; only adjust control rotation clamping logic.

### WorldEvents
- None. This change uses direct state updates and control rotation without new gameplay message events.

### Critical Constraints
- Do not alter existing head movement behavior beyond the seated clamp.
- Clamp must apply only while `bIsSeated` is true; non-seated look remains unchanged.
- Seated look must not jitter when input continues beyond the clamp.
- Server remains authoritative for `bIsSeated` updates (use RPC for client-only unseat flows).

### Edge Cases
- If control rotation is already outside the clamp when seated, the first seated input will snap to the nearest clamped rotation relative to the seated base.
- Yaw wrap-around must be normalized before delta computation and clamping to avoid sudden flips near ±180 degrees.
- Ensure `SeatedBaseRotation` is initialized for clients that only receive `OnRep_IsSeated` (no local `SetIsSeated` call).
- If `CachedPlayerController` is invalid, no clamp should be applied.
- Input inversion/sensitivity must be preserved for seated and non-seated look.

### Acceptance Criteria
- While seated, control rotation yaw/pitch are clamped to ranges relative to the camera facing direction at sit time using the configured clamp values.
- Pushing against the clamp limit does not produce jitter or oscillation.
- Leaving the seated state restores normal, unclamped look.
- Triage seat and hub seat both result in seated clamping while the player is seated.

---

## Assumptions
- [ ] The camera facing direction at the moment of seating is the intended reference frame for clamp offsets.
- [ ] Calling `SetIsSeated` from triage flows will not conflict with existing replication or gameplay logic.
- [ ] Directly setting control rotation for seated look will preserve existing head movement behavior.

---

## Rejected Approaches
### Approach: Clamp after AddControllerYawInput/AddControllerPitchInput
**Tried**: Apply input then clamp by snapping control rotation back each frame.  
**Failed because**: Causes visible jitter/oscillation at the clamp edge when input keeps pushing.  
**Lesson**: Seated look must clamp the desired rotation before applying it.

### Approach: PlayerCameraManager global pitch/yaw limits
**Tried**: Considered using `PlayerCameraManager` view limits.  
**Failed because**: Limits are global and would affect non-seated camera behavior or require complex state switching.  
**Lesson**: Clamp should be applied locally within seated look handling.

### Approach: World-space clamp (absolute yaw/pitch)
**Tried**: Clamp to fixed world-space yaw/pitch ranges.  
**Failed because**: Clamp range did not align with the seated camera facing direction; felt incorrect for seats with varied orientations.  
**Lesson**: Clamp must be relative to the camera facing direction at sit time.

---

## Prototype Validation
### Round 1
**Tested**: Replaced seated look branch in `HandleLookInput` with direct control-rotation clamping (no AddController input while seated).  
**Worked**: Logic removes the input-then-snap feedback loop that causes jitter at clamp limits.  
**Failed**: Not runtime-verified in-engine.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Updated seated clamp approach to compute desired rotation first and set control rotation directly.

### Round 2
**Tested**: Added `ServerSetIsSeated` RPC and wired triage seat enter/exit to set/clear seated state on server + client.  
**Worked**: Call sites are located in triage ability and triage widget deactivation path without requiring new subsystems.  
**Failed**: Not runtime-verified in-engine.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Confirmed RPC and call site locations for authoritative seated updates.

### Round 3
**Tested**: Seated clamp relative to `SeatedBaseRotation` (cached on seat entry) using delta-from-base clamping without AddController input; base capture placed in the seated transition before camera attachment changes.  
**Worked**: Logic clamps in the seated reference frame while avoiding input-then-snap jitter and supports replicated OnRep flows.  
**Failed**: Not runtime-verified in-engine.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Updated seated clamp to use base-relative deltas and to cache base rotation during the seated transition.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs for seated world-space clamp and triage seat integration.
- Documented RPC for server-authoritative seated updates.
- Added prototype validation notes and rejected approaches.

### v2
- Clarified world-space clamping uses absolute yaw/pitch (no SeatedBaseRotation).
- Added prototype validation round for triage seated RPC wiring.

### v3
- Updated requirements and specs to clamp relative to camera facing direction at sit time.
- Added base-rotation caching step for seated clamp.
- Added prototype validation round for base-relative clamping.

---

## User Feedback
The current world-space clamp does not align well in practice. Please change the reference space for the seated clamp.

---

## Blocker
