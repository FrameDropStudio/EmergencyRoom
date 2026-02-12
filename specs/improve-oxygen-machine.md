# Feature: improve-oxygen-machine

## Status: APPROVED

## Requirements

### Problem
Players can carry the oxygen mask too far from its machine and still apply treatment, which breaks the intended tethered behavior of the oxygen setup.

### What the Player Can Do
- The player can pick up the oxygen mask from its oxygen machine and move with it.
- The player can only place/use the mask on a patient while the mask remains within a configurable maximum distance from its owning oxygen machine.
- If the mask is beyond that distance, placing/using it on a patient is blocked.
- While beyond that distance, the placement preview remains in an invalid state.
- If the mask comes back within range, normal valid placement behavior resumes (assuming all existing oxygen conditions are satisfied).

### Acceptance Criteria
- Oxygen machine has an editable variable for max allowed mask distance (machine-to-mask measurement).
- When machine-to-mask distance exceeds that value, oxygen treatment use cannot succeed.
- When machine-to-mask distance exceeds that value, placement preview is invalid.
- Within allowed distance, oxygen treatment behavior remains unchanged from current flow.
- Multiplayer behavior is authoritative (server enforces the same distance rule).

### Out of Scope
- Auto-returning or force-dropping the mask when out of range.
- New UI/message/audio feedback for out-of-range failure.
- Changes to unrelated carry/place systems.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - oxygen machine tunables and mask-placement validation entry points.
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - authoritative server checks in `TryAttachMaskToPatient` and `IsMaskPlacementValid`.
- `Source/LOD/Public/Interaction/EMROxygenMask.h` - mask state and owning machine reference.
- `Source/LOD/Private/Interaction/EMROxygenMask.cpp` - carried/attached transitions and mask state updates.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOxygenTreatment.cpp` - ability path invoking machine validation.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - local placement preview update loop and use-target resolution.
- `Source/LOD/Public/Interaction/EMRItemPlacementComponent.h` - placement result contract (`bIsValid`) used by preview tint.
- `Source/LOD/Private/Interaction/EMRItemPlacementComponent.cpp` - baseline placement validity behavior.

### Existing Patterns
- Oxygen treatment success is server-authoritative via machine validation.
- Placement preview valid/invalid visuals rely on a boolean placement validity result.
- Confirm interaction prefers usable target flow before generic place flow.

### Terminology
- `OwningMachine`: oxygen machine associated with the mask.
- `MaskState`: `AtMachine`, `Carried`, `AttachedToPatient`.
- “Invalid placement preview”: red/invalid preview state driven by placement validity.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMROxygenMachine.h`
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
Add machine-side helpers for both distance limit and socket-aim checks so preview logic can reuse the same oxygen placement semantics.

```cpp
// Source/LOD/Public/Interaction/EMROxygenMachine.h
public:
    bool IsMaskWithinDistanceLimit(const FVector& MaskWorldLocation) const;
    bool IsMaskPlacementSocketAimed(const AEMRPatient* Patient, const FHitResult& HitResult) const;

protected:
    UPROPERTY(EditAnywhere, Category = "EMR|Oxygen|Mask", meta = (ClampMin = "0.0"))
    float MaxMaskDistanceFromMachine = 350.0f;
```

```cpp
// Source/LOD/Private/Interaction/EMROxygenMachine.cpp
bool AEMROxygenMachine::IsMaskWithinDistanceLimit(const FVector& MaskWorldLocation) const
{
    if (MaxMaskDistanceFromMachine <= 0.0f)
    {
        return true; // explicit opt-out
    }

    return FVector::DistSquared(GetActorLocation(), MaskWorldLocation) <= FMath::Square(MaxMaskDistanceFromMachine);
}
```

```cpp
// Source/LOD/Private/Interaction/EMROxygenMachine.cpp
bool AEMROxygenMachine::IsMaskPlacementSocketAimed(const AEMRPatient* Patient, const FHitResult& HitResult) const
{
    ...
    // Reuse existing mesh resolution + socket tolerance logic.
    return IsMaskPlacementValid(ResolvedPatientMesh, HitResult);
    ...
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::UpdatePlacementPreview()
{
    ...
    // Oxygen mask preview is shown only when aiming the patient mask socket.
    // Out-of-range keeps preview visible but invalid.
    ...
}
```

### Implementation Steps
1. Add `MaxMaskDistanceFromMachine` (editable) to `AEMROxygenMachine` under `EMR|Oxygen|Mask`.
2. Add `IsMaskWithinDistanceLimit(const FVector&) const` helper on `AEMROxygenMachine`.
3. In `TryAttachMaskToPatient`, after confirming the mask is carried by the player, reject if machine-to-mask distance exceeds configured limit.
4. Keep rejection server-authoritative only (no client-authoritative treatment success path).
5. Add `IsMaskPlacementSocketAimed` on `AEMROxygenMachine` that resolves patient mesh/socket and reuses socket-tolerance validation for hit targeting.
6. In `AEMRPlayerCharacter::UpdatePlacementPreview`, branch on carried `AEMROxygenMask`:
   - require `FindBestUsableTargetHit` to hit an `AEMRPatient`;
   - require `OwningMachine` to exist and report `IsMaskPlacementSocketAimed(...) == true`;
   - if either fails, hide preview.
7. For oxygen mask with valid patient-socket aim:
   - build preview transform from usable target hit with `BuildPlacementFromHit`;
   - set preview validity from machine distance limit (`IsMaskWithinDistanceLimit`), so out-of-range remains visible but invalid.
8. For non-oxygen items, preserve current behavior (usable-target early hide + generic placement query).
9. Keep all non-oxygen carried-item preview behavior unchanged.

### WorldEvents
- No new WorldEvents are introduced.
- No changes to existing gameplay event tags.
- Authoritative gameplay mutation remains in existing oxygen ability + machine server path.

### Critical Constraints
- Treatment attach success must remain server-authoritative.
- Client preview changes must not grant any gameplay authority.
- The new distance field must be editor-exposed and configurable per machine instance.
- Existing oxygen checks (patient need, socket/tolerance, treatment state, moving state) must remain intact.
- No hard reference lookup by name should be introduced; use existing `OwningMachine` reference.

### Edge Cases
- `MaxMaskDistanceFromMachine <= 0`: interpreted as no distance limit.
- `OwningMachine` missing on carried mask: preview is hidden (cannot validate socket aim); server use still fails through existing ability/machine checks.
- Brief replication delay while moving with mask: client preview may transiently disagree, but server still rejects out-of-range treatment.
- Not aiming patient socket: oxygen preview remains hidden.
- Out-of-range while aiming valid socket: preview stays visible with invalid tint.
- Mask attached to patient path remains unchanged (distance gate is only for carried-to-attach action).

### Acceptance Criteria
- Oxygen machine exposes an editable max mask distance variable.
- If machine-to-mask distance exceeds this value, server rejects mask attachment to patient.
- While carrying oxygen mask, preview is hidden unless player is aiming at the patient mask socket.
- If player aims patient mask socket while out of range, preview is shown as invalid (red).
- If player aims patient mask socket while in range, preview can be valid.
- Returning within range restores previous valid behavior when all existing checks pass.
- Other items and non-oxygen preview behavior are unaffected.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMROxygenMachine` can safely expose a pure distance helper used by both server attach checks and client preview logic.
- [x] Adding the distance gate inside `TryAttachMaskToPatient` compiles cleanly and does not require ability signature changes.
- [x] `AEMRPlayerCharacter::UpdatePlacementPreview` can use `AEMROxygenMask` + `OwningMachine` for local preview validity decisions.
- [x] `UEMRItemPlacementComponent::BuildPlacementFromHit` is usable from preview code to keep invalid preview visible when a usable patient hit exists.
- [x] A machine helper that reuses socket tolerance logic (`IsMaskPlacementSocketAimed`) compiles and is callable from preview code.
- [ ] Client-side replicated transforms for machine/mask are sufficiently current to avoid confusing preview flicker in high latency.
- [ ] Preview-hide behavior outside socket aim feels correct in live first-person camera usage.
- [ ] Out-of-range behavior while directly aiming patient socket keeps a visible invalid preview in live gameplay.

## Rejected Approaches

### Approach: Enforce range using cable physics/collision only
**Tried**: Treat cable component length/collision as the sole constraint.  
**Failed because**: Cable visuals do not guarantee authoritative treatment rejection and are not a deterministic gameplay gate.  
**Lesson**: Keep a deterministic explicit distance check in gameplay code; cable remains visual.

### Approach: Auto-drop or auto-return mask when out of range
**Tried**: Force mask return/drop as soon as distance exceeds threshold.  
**Failed because**: This adds behavior not requested and risks player-friction/regressions in carry flow.  
**Lesson**: Keep scope to blocking patient application + invalid preview only.

### Approach: Keep oxygen preview driven by generic placement query
**Tried**: Reuse `QueryPlacement` for oxygen mask after adding range gate and only tint invalid when needed.  
**Failed because**: It still permits preview in non-socket contexts, which conflicts with the socket-only visibility request.  
**Lesson**: Oxygen preview must be explicitly gated by patient-socket aim, not only by generic placement hits.

## Prototype Validation

### Round 1
**Tested**: Temporary `AEMROxygenMachine` prototype adding configurable max distance, helper function, and server gate in `TryAttachMaskToPatient`.  
**Worked**: Targeted Rider MCP build succeeded for modified oxygen machine files.  
**Failed**: No runtime PIE validation in this round.  
**Wrong Assumptions**: None invalidated.  
**Spec Changes**: Confirmed machine-level helper + server gate is feasible and kept as baseline plan.

### Round 2
**Tested**: Temporary combined prototype in `AEMROxygenMachine` and `AEMRPlayerCharacter::UpdatePlacementPreview` with out-of-range invalid preview handling, including `BuildPlacementFromHit` fallback when a usable patient hit exists.  
**Worked**: Targeted Rider MCP build succeeded for oxygen machine + player character files; compile confirms the fallback preview path is feasible.  
**Failed**: Runtime/PIE visual validation still pending (compile-only validation in this phase).  
**Wrong Assumptions**: The simpler assumption that forcing invalid after `QueryPlacement` alone would always keep preview visible was weak for patient-hit paths; explicit usable-hit fallback is safer.  
**Spec Changes**: Updated implementation to explicitly use `BuildPlacementFromHit` when out-of-range and a usable patient hit exists.

### Round 3
**Tested**: Prototype that introduced machine helper `IsMaskPlacementSocketAimed(...)` and oxygen preview branch that hides preview unless usable target is patient socket, with `BuildPlacementFromHit` and distance-driven validity.  
**Worked**: Targeted Rider MCP build succeeded for all touched files; socket-gated branch is compile-feasible.  
**Failed**: Runtime/PIE behavior not validated in this environment.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Added explicit socket-aim gating requirement for oxygen preview visibility.

### Round 4
**Tested**: Alternate prototype variant combining socket gating with residual generic-query paths for oxygen preview.  
**Worked**: Build still passed.  
**Failed**: Design remained ambiguous for socket-only visibility and risked leaking preview behavior through generic placement logic.  
**Wrong Assumptions**: Assuming mixed generic-query paths are acceptable for oxygen preview was wrong for this UX requirement.  
**Spec Changes**: Locked design to oxygen-specific socket-gated preview path only.

## Changelog
- v0.1: Added initial Technical Specs, assumptions, rejected approaches, and prototype validation Round 1.
- v0.2: Refined preview strategy to keep invalid preview visible on out-of-range patient aiming using `BuildPlacementFromHit`; added Round 2 validation.
- v0.3: Added socket-only oxygen preview visibility design, new machine socket-aim helper, and prototype validation Rounds 3-4.
- v0.1-note: `specs/README.md` was not found in repository; spec format follows existing in-repo conventions.

## User Feedback
- Hide the preview mesh except when the player is aiming at the patient socket to place the oxygen mask.
