# Feature: Improving IVStand treatment

## Status: APPROVED

## Requirements

### Problem
Players don’t get clear feedback about when the IV stand decal is in the correct position to confirm treatment.

### What the Player Can Do
- The player sees the decal change to green when it is correctly aligned/within the valid range for success.
- The player sees the decal return to red when it is not in the valid range.
- The player uses this visual cue to know when clicking confirm will succeed.
- All players see the same color state (not just the operator).

### Acceptance Criteria
- While IV stand treatment is active, the decal visibly switches to green when the target is in range.
- The decal switches back to red when it leaves the valid range.
- The color change updates in real time during decal movement, not only on confirm.
- The feature does not alter the existing success/failure logic—only visual feedback.
- The decal uses the existing material with its `TintColor` parameter to drive the color.

### Out of Scope
- Changing success tolerance, movement behavior, or treatment rules.
- New UI elements or audio cues.
- Creating new decal materials.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - IV stand component definitions and editable decal properties.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - Decal movement, tolerance check, and treatment flow.

### Existing Patterns
- Decal active state is driven by `bDecalActive` and `UpdateDecalVisibility()`.
- “In range” logic already exists via `IsDecalWithinTolerance()`.

### Terminology
- “Decal” = needle placement marker.
- “Tolerance” = valid range for success.
- “Operator” = player currently performing the IV treatment.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - add decal color parameters, MID storage, and helper declarations.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - update decal color based on range and wire OnRep handling.

### Data Structures
```cpp
// EMRIntravenousMedicationStand.h

UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Decal")
FName DecalColorParameterName = TEXT("TintColor");

UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Decal")
FLinearColor DecalReadyColor = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f);

UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Decal")
FLinearColor DecalNormalColor = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f);

void UpdateDecalColor(bool bInRange);
bool IsOffsetWithinTolerance(const FVector& Offset) const;

UPROPERTY(Transient)
TObjectPtr<UMaterialInstanceDynamic> NeedleDecalMID = nullptr;
```

### Implementation Steps
1. Add decal color parameter name + ready/normal colors as editable defaults in `AEMRIntravenousMedicationStand`.
2. Add `NeedleDecalMID` and `UpdateDecalColor(bool bInRange)` to drive the `TintColor` parameter.
3. Add `IsOffsetWithinTolerance(const FVector&)` and update `IsDecalWithinTolerance()` to call it for server checks.
4. In `UpdateDecalMovement`, call `UpdateDecalColor(IsDecalWithinTolerance())` on the server each tick.
5. In `OnRep_DecalOffset`, call `UpdateDecalColor(IsOffsetWithinTolerance(DecalOffset))` so clients update when the replicated offset changes.
6. In `OnRep_CurrentPatient` and `OnRep_DecalActive`, call `UpdateDecalColor(IsOffsetWithinTolerance(DecalOffset))` to cover late-joiners/visibility changes.
7. In `TryStartTreatment`, `StopTreatment`, and when the patient changes, reset the decal color to normal (red) or current state as appropriate.

### WorldEvents
- None added. This feature only updates replicated state and a local MID on the decal.

### Critical Constraints
- The decal must use its existing material and the `TintColor` parameter.
- No changes to treatment success/failure logic or input handling.
- Color state must be visible to all players (not only the operator).
- Server remains authoritative for the decal offset and tolerance checks.

### Edge Cases
- Missing patient mesh or socket: decal stays hidden; color updates should no-op safely.
- Treatment ends early or patient leaves: decal resets to normal red.
- Decal deactivated or completion pending: color updates should not crash or leave stale MIDs.
- Clients update on `DecalOffset` replication; the color change cadence should match the net update interval.

### Acceptance Criteria
- The decal turns green when the server deems it within tolerance and red otherwise.
- All clients see the same in-range color state.
- No gameplay logic changes outside visual feedback.

---

## Assumptions
- [ ] The IV decal material uses a `TintColor` vector parameter (name matches `DecalColorParameterName`).
- [ ] Creating a MID on the decal component is safe for this actor and won’t be overridden by BP construction.
- [ ] `DecalNetUpdateInterval` provides acceptable visual latency for clients.

---

## Rejected Approaches

### Approach: Swap decal materials instead of parameter
**Tried**: Considered switching between two decal materials for red/green.
**Failed because**: Requirement is to use the existing material’s `TintColor` parameter.
**Lesson**: Keep the change to a single material and drive color via MID.

### Approach: Replicate a separate `bDecalInRange` boolean
**Tried**: Considered replicating an explicit in-range flag to drive color on clients.
**Failed because**: Clients can derive the same state from the already-replicated `DecalOffset`, avoiding extra replication.
**Lesson**: Reuse existing replicated data when possible.

---

## Prototype Validation

### Round 1
**Tested**: Added a replicated `bDecalInRange`, created a MID on the decal, and set `TintColor` on tick/OnRep to drive red/green.
**Worked**: MID creation + `SetVectorParameterValue` matches existing patterns (e.g., LabAnalyzer tube decals).
**Failed**: No runtime test performed (code-only prototype).
**Wrong Assumptions**: None found.
**Spec Changes**: Added replicated in-range state and decal color fields.

### Round 2
**Tested**: Dropped `bDecalInRange`, computed in-range from `DecalOffset`, and updated color in `OnRep_DecalOffset` plus server tick.
**Worked**: Avoids extra replication; uses the same offset data all clients already receive.
**Failed**: No runtime test performed (code-only prototype).
**Wrong Assumptions**: None found.
**Spec Changes**: Replaced replicated boolean with `IsOffsetWithinTolerance` + OnRep-based color updates.

---

## Changelog

### v0
- Initial draft with technical specs and prototype findings.

### v1
- Remove replicated in-range flag; derive color from replicated `DecalOffset`.

---

## Blocker
