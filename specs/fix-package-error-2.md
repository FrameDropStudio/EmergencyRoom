# Feature: Fix package error 2

## Status: APPROVED

## Requirements

### Problem
Packaging fails on UE 5.7 due to removed physics API usage, and ultrasound-specific player arm physics is no longer desired.

### What the Player Can Do
- The player can still perform the ultrasound exam normally.
- The player’s arm/hand is no longer driven by ultrasound-specific physics or physical animation.

### Acceptance Criteria
- Packaging succeeds without errors from `GetPhysicalAnimationProfileNames`.
- Ultrasound exam flow still works (start/stop, probe behavior, UI, scoring).
- All ultrasound-related player physics/physical animation code is removed.
- Ultrasound machine no longer validates player arm bone or physics profiles.

### Out of Scope
- Redesigning ultrasound gameplay, UI, or probe interaction logic.
- Changes to patient animations or probe movement rules beyond removing player arm physics.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Validates player arm bone and physical animation profiles; contains the failing API call.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implements ultrasound arm physics start/stop and uses `UPhysicalAnimationComponent`.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares ultrasound physical animation fields and accessors.

### Existing Patterns
- Ultrasound exam startup validates player mesh, arm bone, and physical animation profile before proceeding.
- Player ultrasound physics is encapsulated in `BeginUltrasoundArmPhysics` / `EndUltrasoundArmPhysics` with a dedicated `UPhysicalAnimationComponent`.

### Terminology
- “Player physics/physical animation” refers to ultrasound-specific physical animation and bone/physics asset validation tied to the player’s arm.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Remove the player arm/physics validation block and the dependency on `UPhysicsAsset::GetPhysicalAnimationProfileNames`.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Remove ultrasound physical animation component setup and the begin/end physics routines.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Remove ultrasound physical animation accessors/fields and related private state.

### Data Structures
```cpp
// Remove from AEMRPlayerCharacter (header + cpp):
void BeginUltrasoundArmPhysics();
void EndUltrasoundArmPhysics();
FName GetUltrasoundArmRootBone() const;
FName GetUltrasoundPhysicalAnimationProfile() const;
TObjectPtr<UPhysicalAnimationComponent> UltrasoundPhysicalAnimationComponent;
FName UltrasoundArmRootBone;
FName UltrasoundPhysicalAnimationProfile;
float UltrasoundPhysicalStrength;
bool bUltrasoundPrevCollisionValid;
ECollisionEnabled::Type UltrasoundPrevCollision;
TWeakObjectPtr<USkeletalMeshComponent> UltrasoundPhysicsMesh;
```

### Implementation Steps
1. In `AEMRUltrasoundMachine::TryStartExam`, delete the block that:
   - Resolves the player mesh
   - Checks arm bone validity
   - Checks physical animation profile presence
   - Calls `GetPhysicalAnimationProfileNames`
2. Remove `#include "PhysicsEngine/PhysicsAsset.h"` from `EMRUltrasoundMachine.cpp` if unused after step 1.
3. In `AEMRPlayerCharacter` (header + cpp):
   - Delete the ultrasound physical animation accessor methods.
   - Delete the `BeginUltrasoundArmPhysics` / `EndUltrasoundArmPhysics` definitions and declarations.
   - Remove `UPhysicalAnimationComponent` creation in the constructor.
   - Remove ultrasound physical animation fields and state tracking fields.
4. Remove now-unused includes (`PhysicalAnimationComponent.h`, `PhysicsAsset.h`, `SkeletalBodySetup.h`) from `EMRPlayerCharacter.cpp`.
5. Re-run a quick project search to confirm no remaining references to removed symbols.

### WorldEvents
- None. No gameplay state mutations or event dispatch changes.

### Critical Constraints
- Ultrasound exam flow must remain intact: start/stop, probe behavior, UI, scoring.
- No arm bone or physical animation validation remains in ultrasound exam startup.
- Do not add replacement physics/IK behavior.

### Edge Cases
- Removing UPROPERTY fields can invalidate BP defaults referencing them; any BP compile issues should be resolved by removing/clearing those references.

### Acceptance Criteria
- Packaging succeeds without the `GetPhysicalAnimationProfileNames` error.
- Ultrasound exam still functions end-to-end without any player arm physics/physical animation logic.

---

## Assumptions
- [x] No other C++ references to ultrasound physical animation fields/functions exist outside the files listed (validated with ripgrep).
- [ ] No Blueprint assets rely on the removed `UPhysicalAnimationComponent` or ultrasound physics fields (Developer should confirm in-editor if needed).

---

## Rejected Approaches

### Approach: Replace `GetPhysicalAnimationProfileNames` with another API
**Tried**: Considered updating to an alternate physics-profile lookup.  
**Failed because**: Requirement explicitly removes all ultrasound player physics/physical animation; no replacement needed.  
**Lesson**: Simplest fix is full removal of ultrasound physics logic.

---

## Prototype Validation

### Round 1
**Tested**: Removed ultrasound physics validation in `TryStartExam` and removed ultrasound physical animation fields/methods from `AEMRPlayerCharacter`.  
**Worked**: All references to removed symbols disappeared in project search; no dependent C++ call sites remained.  
**Failed**: No full build or runtime test performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added explicit removal list and assumptions about BP dependencies.

### Round 2
**Tested**: Temporarily removed the `TryStartExam` validation block and `PhysicsAsset` include; verified `GetPhysicalAnimationProfileNames` is no longer referenced.  
**Worked**: Project-wide search confirmed no remaining references to the removed API.  
**Failed**: No runtime build/test performed.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft
- Added technical specs for removing ultrasound physics/physical animation

### v1
- Second architect pass validation (no spec changes)

---

## Blocker
