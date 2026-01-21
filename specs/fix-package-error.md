&# Feature: Fix package error

## Status: APPROVED

## Requirements

### Problem
Packaging produces a deprecation warning that blocks clean builds for UE 5.7, and the project risks failing to compile on the next engine release.

### What the Player Can Do
- The player experiences no change in gameplay or visuals.
- The game still packages and launches as before.

### Acceptance Criteria
- Windows packaging completes without the C4996 warning about `USkinnedMeshComponent::SkeletalMesh`.
- Gameplay behavior in the affected feature is unchanged (no regressions around the ultrasound/physics flow).

### Out of Scope
- Reworking character assets or mesh definitions.
- Behavior changes or refactors unrelated to the packaging warning.

### Open Questions (if any)
- Should we eliminate only the current warning in `EMRPlayerCharacter.cpp`, or also scan/fix any other deprecated mesh API usage in the project? (Assumption: only fix the reported warning.)

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Contains direct access to `SkeletalMesh` that triggers the packaging warning.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterCatalog.h` - Holds `USkeletalMesh` references used by lobby preview code (likely unaffected, but related).
- `Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp` - Uses `SetSkeletalMesh` for preview mesh setup.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterDisplayActor.cpp` - Uses `SetSkeletalMesh` for display mesh setup.

### Existing Patterns
- Mesh setup in lobby uses `SetSkeletalMesh` on `USkeletalMeshComponent`.
- The warning is triggered only by direct member access (`PlayerMesh->SkeletalMesh`).

### Terminology
- “Packaging” refers to Windows UAT build output.
- “PlayerMesh” refers to the player’s `USkeletalMeshComponent` used in ultrasound physics logging.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Replace deprecated skeletal mesh property access with the UE 5.7 getter.

### Data Structures
```cpp
const USkeletalMesh* SkeletalMesh = PlayerMesh->GetSkeletalMeshAsset();
```

### Implementation Steps
1. In `AEMRPlayerCharacter::BeginUltrasoundArmPhysics`, replace direct access to `PlayerMesh->SkeletalMesh` with `PlayerMesh->GetSkeletalMeshAsset()`.
2. Keep logging and behavior identical; only the getter call changes.

### WorldEvents
- None. No gameplay state mutations or event dispatch changes.

### Critical Constraints
- Do not change gameplay behavior or physics flow; logging output should remain equivalent.
- Use UE 5.7 approved API (`GetSkeletalMeshAsset`) on `USkeletalMeshComponent`.

### Edge Cases
- `GetSkeletalMeshAsset()` can return null; existing `GetNameSafe` already handles null in logs.

### Acceptance Criteria
- The C4996 warning about `USkinnedMeshComponent::SkeletalMesh` no longer appears during packaging.
- Ultrasound arm physics flow behaves the same during runtime.

---

## Assumptions
- [x] `USkeletalMeshComponent::GetSkeletalMeshAsset()` exists in UE 5.7 and returns `USkeletalMesh*` (verified in engine source).
- [x] The only direct deprecated property access in project code is in `EMRPlayerCharacter.cpp` (verified with ripgrep).

---

## Rejected Approaches

### Approach: Use `GetSkinnedAsset()`
**Tried**: Considered for USkinnedMeshComponent generality.  
**Failed because**: For `USkeletalMeshComponent`, UE 5.7 guidance prefers `GetSkeletalMeshAsset()` for skeletal meshes.  
**Lesson**: Use the component-specific getter to avoid API ambiguity.

---

## Prototype Validation

### Round 1
**Tested**: Replaced `PlayerMesh->SkeletalMesh` with `PlayerMesh->GetSkeletalMeshAsset()` in `BeginUltrasoundArmPhysics`.  
**Worked**: Change is API-valid per UE 5.7 headers; no behavioral changes implied.  
**Failed**: No runtime compile test performed in this phase.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added explicit use of `GetSkeletalMeshAsset()` in Technical Specs and constraints.

### Round 2
**Tested**: Re-validated UE 5.7 headers for `USkeletalMeshComponent::GetSkeletalMeshAsset()` and searched project for other direct `SkeletalMesh` member access.  
**Worked**: API is present and intended for `USkeletalMeshComponent`; only one deprecated property access found in project code.  
**Failed**: No additional runtime validation.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft
- Added technical specs for UE 5.7 mesh API change

### v1
- Second architect pass validation (no spec changes)

---

## Blocker
