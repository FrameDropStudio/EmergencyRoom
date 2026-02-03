# Feature: Add watch sockets per state

## Status: APPROVED

## Requirements

### Problem
The watch mesh does not stay aligned across different player states. The player needs separate watch attachment positions for each state so the watch looks correct while standing/seated and while toggling the watch.

### What the Player Can Do
- When standing idle, the watch appears at the correct standing-idle position.
- When using LookWatch while standing, the watch appears at the correct standing-watch position.
- When seated idle, the watch appears at the correct seated-idle position.
- When using LookWatch while seated, the watch appears at the correct seated-watch position.
- Other players see the same correct watch placement for each state.

### Acceptance Criteria
- The watch mesh attaches to the correct socket/offset for all four states: standing idle, standing LookWatch, seated idle, seated LookWatch.
- Switching between states updates the watch position smoothly (no snapping).
- If the socket for a state is missing, the watch stays at the last valid position.
- Standing behavior stays correct.
- Seated behavior stays correct.
- Watch availability and toggle flow are unchanged.

### Out of Scope
- New watch features or UI changes
- New seating systems or new seat types
- Changes to watch availability rules
- Retargeting or replacing animations

### Open Questions
- None

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Defines watch mesh/socket/transform properties and `bIsSeated`/`bLookingAtWatch`.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - `InitializeThirdPersonWatchMesh()` attaches the watch mesh to the socket and applies transform; watch state changes happen here.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleWatch.cpp` - Toggles `bLookingAtWatch` via ability.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` and other seating flows - Set `bIsSeated`.

### Existing Patterns
- Watch mesh attachment uses a single `ThirdPersonWatchSocketName` + `ThirdPersonWatchMeshTransform`.
- Watch toggle state uses `bLookingAtWatch` (replicated) on `AEMRPlayerCharacter`.
- Seating uses `bIsSeated` (replicated) on `AEMRPlayerCharacter`.

### Terminology
- "Seated" = `bIsSeated` on the player character.
- "LookWatch" = `bLookingAtWatch` on the player character.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Add per-state watch socket configs, watch state enum, and blend fields.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implement watch socket selection, smooth blending, and state updates.
- `Content/EmergencyRoom/Characters/Player/*` (editor) - Add the four sockets on the player skeletal mesh/skeleton and assign names in the new properties.

### Data Structures
```cpp
UENUM()
enum class EEMRWatchSocketState : uint8
{
    StandingIdle,
    StandingWatch,
    SeatedIdle,
    SeatedWatch
};

USTRUCT(BlueprintType)
struct FEMRWatchSocketConfig
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
    FName SocketName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
    FTransform RelativeTransform = FTransform::Identity;
};

// AEMRPlayerCharacter (new properties)
UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
FEMRWatchSocketConfig WatchSocketStandingIdle;
UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
FEMRWatchSocketConfig WatchSocketStandingLook;
UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
FEMRWatchSocketConfig WatchSocketSeatedIdle;
UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
FEMRWatchSocketConfig WatchSocketSeatedLook;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson", meta = (ClampMin = "0.0"))
float WatchSocketBlendDuration = 0.15f;
```

### Implementation Steps
1. Add `EEMRWatchSocketState` and `FEMRWatchSocketConfig` to `EMRPlayerCharacter.h`.
2. Add four per-state socket configs + `WatchSocketBlendDuration` to the character.
3. Change `bLookingAtWatch` to `ReplicatedUsing=OnRep_LookingAtWatch` and implement `OnRep_LookingAtWatch()` to refresh the watch attachment on simulated proxies.
4. Add helper methods:
   - `ResolveWatchSocketState()` (based on `bIsSeated` + `bLookingAtWatch`).
   - `GetWatchSocketConfig(State)` to select the correct config.
   - `IsWatchSocketValid()` that checks socket existence and logs once per state.
   - `BeginWatchSocketBlend()` and `UpdateThirdPersonWatchBlend()` for smooth transitions.
   - `AttachThirdPersonWatchMesh()` to attach to a socket and apply relative transform.
5. Update `InitializeThirdPersonWatchMesh()` to call `RefreshThirdPersonWatchMesh(true)` instead of attaching a single socket.
6. Call `RefreshThirdPersonWatchMesh()` when:
   - `SetLookingAtWatch()` is called
   - `OnRep_LookingAtWatch()` fires
   - `SetIsSeated()` is called
   - `OnRep_IsSeated()` fires
7. Update `Tick()` to run `UpdateThirdPersonWatchBlend()` when a blend is active.
8. Extend `UpdateTickState()` to keep ticking while watch socket blending is active.
9. In editor, add four sockets to the player skeletal mesh/skeleton (one per state) and assign the socket names + offsets to the new per-state properties.

### WorldEvents
- None (pure visual attachment changes on the character).

### Critical Constraints
- Smoothly blend when switching socket states.
- If the socket for the desired state is missing, leave the watch at the last valid position (no reattach or snap).
- Do not alter watch availability or toggle flow.
- Do not change seated/standing animations or gameplay logic.

### Edge Cases
- Socket missing for new state: log once per state and keep current attachment.
- State changes while a blend is already active: restart blend from the current world transform.
- Simulated proxies need state changes via `OnRep_LookingAtWatch` to keep watch alignment.

### Acceptance Criteria
- The watch mesh attaches to the correct socket/offset for all four states.
- Switching between states updates the watch position smoothly.
- Missing socket leaves the watch at the last valid position.
- No changes to watch availability/toggle flow.

---

## Assumptions
<!-- Developer validates during implementation -->
- [ ] The player skeletal mesh/skeleton supports four distinct watch sockets.
- [ ] The watch mesh is meant to remain attached to the player mesh (not a separate actor).
- [ ] It is acceptable to blend the watch transform over a short duration (default 0.15s).

---

## Rejected Approaches

### Approach: Single socket + per-state offsets only
**Tried**: Considered using a single socket and switching relative offsets.
**Failed because**: Different wrist poses between animations require different socket bases, not just offsets.
**Lesson**: Use per-state sockets to match animation-driven bone transforms.

### Approach: Tick-driven continuous follow without attachment
**Tried**: Considered keeping the watch unattached and fully updating world transforms every tick.
**Failed because**: Unnecessary per-frame updates when not blending and higher risk of drift.
**Lesson**: Blend during transitions, then reattach to sockets.

---

## Prototype Validation

### Round 1
**Tested**: Prototyped per-state socket configs, watch-state resolution, blend logic, and OnRep updates in `AEMRPlayerCharacter`.
**Worked**: The logic is localized to the character and does not require changes to GAS or AnimBP.
**Failed**: No runtime validation (editor unavailable).
**Wrong Assumptions**: None.
**Spec Changes**: Added OnRep handling for `bLookingAtWatch` and blend tick gating.

### Round 2
**Tested**: Adjusted blend update to use the pending socket name/transform for validation during blending (avoids mismatches if config changes mid-blend).
**Worked**: Blend logic still derives target transforms from the socket each tick and keeps attachment stable.
**Failed**: No runtime validation (editor unavailable).
**Wrong Assumptions**: None.
**Spec Changes**: Clarified that blend should validate against the pending socket config.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, data structures, and blend/update logic.

### v2
- Refined blend validation to use pending socket config.

---

## Blocker
