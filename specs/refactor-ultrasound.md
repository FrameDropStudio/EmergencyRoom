# Feature: Refactor Ultrasound

## Status: APPROVED

## Requirements

### Problem
The current ultrasound probe handling feels unstable and can visually clip or jitter against the patient, which breaks immersion during the exam.

### What the Player Can Do
- While performing an ultrasound exam, the player can move the probe smoothly across the patient’s skin.
- The probe stays visibly on the skin surface at all times, without sinking into the body.
- The hand/probe feels like it “sticks” to the body and naturally follows the body’s contours while moving.
- The probe’s orientation always aligns to the skin surface direction, staying flat against the body (e.g., on the patient’s side).
- Once the probe reaches the target, it locks in place.
- The probe can slide anywhere on the patient’s skin (no region restrictions for now).
- The overall ultrasound exam flow (starting, moving the probe, locking to a target, completing the exam) remains intact and playable.

### Acceptance Criteria
- The probe never visibly penetrates the patient’s body during movement.
- Movement across the patient is stable (no jitter/popping) and feels like sliding along the surface.
- The probe’s orientation consistently follows the skin surface normal (stays flat to the body).
- The probe locks in place when it reaches the target.
- Existing ultrasound exam interactions (including reaching the target and completing the exam) still work as expected.

### Out of Scope
- Changes to the ultrasound exam UI/slider minigame.
- Changes to ultrasound target selection logic or pathology data.
- New player inputs or control schemes.

### Open Questions
- None.

---

## User Feedback
User wants the ultrasound skin proxy to be provided via a variable on `AEMRPatient`, set per patient blueprint in the editor. The ultrasound exam should use that proxy mesh for tracing, enabling accurate per-Metahuman surfaces.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` — declares probe movement settings, target-lock state, and hand target updates.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` — current probe positioning logic (`UpdateProbePosition`), target locking, and hand target updates.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` — ultrasound hand/arm IK targets and physics settings.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` — sets ultrasound hand targets and applies physical animation for the arm.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` — exposes ultrasound hand target data to animation.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` — reads ultrasound target data each tick for animation/IK.

### Existing Patterns
- Ultrasound probe motion is driven on the machine tick and replicated via `ProbeWorldLocation/Rotation`.
- The machine updates the player’s hand target each tick via `SetUltrasoundHandTarget`.
- Ultrasound uses physical animation on the player arm while the exam is active.

### Terminology
- Operator = the player performing the exam (`CurrentOperator`).
- Probe lock = when the probe reaches the target socket (`bProbeLocked`).
- Target socket = the patient socket the exam wants the probe to reach.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` — add proxy mesh asset variables and accessors.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` — create/attach proxy component at runtime for tracing.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` — add surface trace settings, helpers, and cached surface state.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` — implement proxy component tracing, surface-aligned rotation, and server-authoritative probe updates.
- Patient blueprint(s) in `Content/` — assign the proxy mesh asset per patient class (no manual component placement required).

### Data Structures
```cpp
// EMRPatient.h

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound")
TObjectPtr<UStaticMesh> UltrasoundSkinProxyMesh = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound")
FTransform UltrasoundSkinProxyOffset = FTransform::Identity;

UPROPERTY(Transient)
TObjectPtr<UStaticMeshComponent> UltrasoundSkinProxyComponent = nullptr;

UStaticMeshComponent* GetOrCreateUltrasoundSkinProxyComponent();
UStaticMeshComponent* GetUltrasoundSkinProxyComponent() const;

// EMRUltrasoundMachine.h

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe", meta = (ClampMin = "0.0"))
float ProbeSurfaceOffset = 1.5f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe", meta = (ClampMin = "0.0"))
float ProbeSurfaceTraceDistance = 80.0f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe", meta = (ClampMin = "0.0"))
float ProbeSurfaceSweepRadius = 2.0f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe")
TEnumAsByte<EAxis::Type> ProbeSurfaceNormalAxis = EAxis::X;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe")
TEnumAsByte<EAxis::Type> ProbeSurfaceTangentAxis = EAxis::Y;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe")
FRotator ProbeSurfaceRotationOffset = FRotator::ZeroRotator;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe")
bool bClampProbeToLocalBounds = false;

TWeakObjectPtr<UStaticMeshComponent> CachedSkinProxyComponent;
FVector LastProbeContactPoint = FVector::ZeroVector;
FVector LastProbeSurfaceNormal = FVector::UpVector;
bool bHasProbeSurfaceHit = false;

UStaticMeshComponent* ResolveSkinProxyComponent();
bool TraceProbeSurface(
    const FTransform& AnchorTransform,
    const FVector& DesiredPlanePoint,
    FHitResult& OutHit) const;
FRotator MakeProbeSurfaceRotation(
    const FTransform& AnchorTransform,
    const FVector& SurfaceNormal) const;
```

### Implementation Steps
1. **Patient proxy mesh asset**
   - Add `UltrasoundSkinProxyMesh` and `UltrasoundSkinProxyOffset` to `AEMRPatient`.
   - Implement `GetOrCreateUltrasoundSkinProxyComponent()`:
     - If no mesh asset is set, return `nullptr`.
     - If component already exists, return it.
     - Otherwise `NewObject<UStaticMeshComponent>(this)`:
       - `SetStaticMesh(UltrasoundSkinProxyMesh)`
       - `SetupAttachment(GetMesh())`
       - `SetRelativeTransform(UltrasoundSkinProxyOffset)`
       - `SetCollisionEnabled(ECollisionEnabled::QueryOnly)`
       - `SetCollisionResponseToAllChannels(ECR_Ignore)` (avoid interfering with other traces)
       - `SetHiddenInGame(true)`
       - `SetMobility(EComponentMobility::Movable)`
       - `RegisterComponent()`
2. **Skin proxy discovery + caching**
   - Add `ResolveSkinProxyComponent()` in `EMRUltrasoundMachine.cpp`:
     - Call `CurrentPatient->GetOrCreateUltrasoundSkinProxyComponent()` and cache in `CachedSkinProxyComponent`.
     - If not found, log a warning and fallback to existing skeletal mesh closest-point logic.
3. **Server-authoritative tick**
   - Mirror the pattern in `EMRXRayMachine::Tick`:
     - On non-authority, only update cached patient references and return.
     - Run probe movement/locking and slider phase only on server.
4. **Surface projection**
   - Update `UpdateProbePosition` to:
     - Apply input to `ProbeLocalOffset` and (optionally) clamp when `bClampProbeToLocalBounds` is true.
     - Build a desired plane point using the anchor transform and local offsets.
     - Call `TraceProbeSurface`:
       - Start/end along `ProbeSurfaceNormalAxis` (anchor axis) using `±ProbeSurfaceTraceDistance`.
       - If proxy component is valid:
         - Use `UPrimitiveComponent::SweepComponent` when `ProbeSurfaceSweepRadius > 0`.
         - Otherwise use `UPrimitiveComponent::LineTraceComponent`.
         - Set `bTraceComplex = true` for both.
       - If proxy component is missing: fallback to `GetClosestPointOnCollision`.
     - On hit: set `LastProbeContactPoint`, `LastProbeSurfaceNormal`, compute rotation via `MakeProbeSurfaceRotation`, then set `ProbeWorldLocation = Contact + Normal * ProbeSurfaceOffset`.
     - On miss: keep last valid contact/normal (no movement).
5. **Surface-aligned rotation**
   - Implement `MakeProbeSurfaceRotation`:
     - Take the anchor’s `ProbeSurfaceTangentAxis`, project it onto the surface plane (orthogonal to normal).
     - If projection is degenerate, pick the other axis (Y/Z) as fallback.
     - Build an orthonormal basis with `Normal` and `Tangent`.
     - Apply `ProbeSurfaceRotationOffset` to align with the probe mesh’s authored orientation.
6. **Locking logic**
   - Update `ValidateProbeTarget` to compare socket distance against `LastProbeContactPoint` (not the offset world location).
   - When within tolerance, set `bProbeLocked = true` and keep the current surface-aligned transform (no snapping to socket rotation).
7. **Reset/cleanup**
   - Clear `CachedSkinProxyComponent`, `bHasProbeSurfaceHit`, and cached surface data in `ResetExamState`.

### WorldEvents
- No new GameplayMessageSubsystem events.
- Existing ultrasound completion still dispatches the GAS gameplay event (`EMRTags::Abilities::Exam::Ultrasound`) via `TrySendExamGameplayEvent`.

### Critical Constraints
- Probe surface projection, target locking, and slider phase remain **server authoritative**.
- Probe orientation must align to **surface normal** every update (including when locking).
- Skin proxy mesh asset must use **complex collision** to avoid clipping; if not available, fall back with a warning (but behavior may degrade).
- Probe must lock once in target tolerance; no continued sliding after lock.

### Edge Cases
- Patient has no proxy mesh asset → warn and fallback to `GetClosestPointOnCollision`.
- Trace misses (off the body) → keep last valid contact to avoid popping.
- Tangent axis nearly parallel to surface normal → fallback to alternate axis for rotation basis.
- Patient detaches mid-exam → reset cached surface state and lock state.

### Acceptance Criteria
- Probe never visibly penetrates the patient surface during movement.
- Probe smoothly slides along the skin and stays aligned to the local surface normal.
- Probe locks in place once within target tolerance.
- Ultrasound exam flow (start, move, lock, complete) remains unchanged.

---

## Assumptions
- [ ] Each patient blueprint sets `UltrasoundSkinProxyMesh` to a static mesh asset that matches the patient body/clothing silhouette in the exam pose.
- [ ] Proxy mesh assets use **Use Complex as Simple** collision.
- [ ] The proxy mesh origin and `UltrasoundSkinProxyOffset` align the proxy to the patient mesh without per-frame adjustments.
- [ ] The probe mesh’s authored orientation can be aligned to surface normals using `ProbeSurfaceRotationOffset` without additional asset changes.
- [ ] Existing IK consumes `UltrasoundHandTargetLocation/Rotation` to drive the operator’s hand (no anim graph refactor needed).

---

## Rejected Approaches

### Approach: Keep skeletal mesh closest-point projection
**Tried**: Use `USkeletalMeshComponent::GetClosestPointOnCollision` as the surface projection source.  
**Failed because**: It relies on simple collision and produces clipping/jitter on curved surfaces.  
**Lesson**: We need complex collision from a dedicated proxy for stable contact.

### Approach: Physics-driven arm/probe only
**Tried**: Rely on physical animation to push the hand/probe into position.  
**Failed because**: Physics introduces instability and does not guarantee surface adherence.  
**Lesson**: Use IK targets driven by trace-derived contact points.

### Approach: Trace skeletal meshes with per-poly collision
**Tried**: Use `SetEnablePerPolyCollision(true)` on Metahuman skeletal meshes and trace directly.  
**Failed because**: High cost on complex meshes and inconsistent results across multiple clothing components.  
**Lesson**: A per-patient proxy mesh is more predictable and configurable.

---

## Prototype Validation

### Round 1
**Tested**: A complex line trace along the anchor normal using `LineTraceSingleByChannel` with `bTraceComplex = true` in `EMRUltrasoundMachine::UpdateProbePosition`.  
**Worked**: The API supports complex traces in this context and returns a valid `FHitResult` path without additional engine changes.  
**Failed**: No compile-time validation available in this environment.  
**Wrong Assumptions**: None confirmed yet.  
**Spec Changes**: Added trace/sweep plan with `bTraceComplex` and proxy requirement.

### Round 2
**Tested**: A sphere sweep using `SweepSingleByChannel` with `FCollisionShape::MakeSphere` and `bTraceComplex = true` to validate sweep-based projection.  
**Worked**: Sweep APIs are available and match the intended usage for probe surface projection.  
**Failed**: No compile-time validation available in this environment.  
**Wrong Assumptions**: None confirmed yet.  
**Spec Changes**: Confirmed sweep-based projection feasibility.

### Round 3
**Tested**: `UPrimitiveComponent::LineTraceComponent` and `UPrimitiveComponent::SweepComponent` are available for component-only tracing.  
**Worked**: Both functions exist in UE 5.7 `PrimitiveComponent` and support `bTraceComplex`.  
**Failed**: No compile-time validation available in this environment.  
**Wrong Assumptions**: None confirmed yet.  
**Spec Changes**: Switched to proxy component tracing to avoid world collisions.

### Round 4
**Tested**: Proxy component can ignore all channels while still supporting component-only traces.  
**Worked**: `LineTraceComponent`/`SweepComponent` operate directly on the component BodyInstance, independent of channel responses.  
**Failed**: No compile-time validation available in this environment.  
**Wrong Assumptions**: None confirmed yet.  
**Spec Changes**: Proxy component collision response set to ignore all channels to avoid interfering with other traces.

---

## Changelog

### v0
- Initial draft

### v1
- Added full Technical Specs, assumptions, rejected approaches, and prototype validation round 1.

### v2
- Clarified trace parameters, actor ignores, and added prototype validation round 2.

### v3
- Switched to per-patient proxy mesh asset on `AEMRPatient` and component-only tracing. Added rounds 3-4 validation notes.

---

## Blocker
