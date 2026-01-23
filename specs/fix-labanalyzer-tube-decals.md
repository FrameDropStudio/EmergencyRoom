# Feature: Fix LabAnalyzer tube decals

## Status: APPROVED

## Requirements
### Problem
Players can’t see the Lab Analyzer tube’s test markers while carrying it because the visible first-person tube preview lacks those markers.

### What the Player Can Do
- When carrying a patient Lab Analyzer tube, the player sees the same colored test markers on the first-person tube preview.
- The visible markers reflect the tube’s current test state and update as the tube’s tests change.
- If a tube becomes abandoned (patient leaves), its markers remain visible in first-person.
- Balance tubes show no markers in first-person.
- When not carrying a Lab Analyzer tube, no tube markers are shown.

### Acceptance Criteria
- Picking up a patient Lab Analyzer tube shows colored test markers on the first-person tube preview.
- The marker set and colors match the carried tube’s current test state and update when that state changes.
- If a tube becomes abandoned, its markers remain visible in first-person.
- Balance tubes show no markers in first-person.
- Switching to a different carried item or dropping the tube removes the tube markers from view.
- Placement preview (ghost) does not show tube markers.

### Out of Scope
- Changing Lab Analyzer test logic, queues, or completion flow.
- Altering world-space tube appearance or decal art.
- UI/HUD changes.
- Adding markers to placement preview.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - Defines tube decal settings (`TestDecalTag`, color parameter) and state used for markers.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Caches `UDecalComponent` markers by tag and updates visibility/colors in `UpdateDecalMarkers`, called from `OnRep_TubeState`.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares `FirstPersonCarriedItemMesh` (owner-only preview mesh) and placement preview mesh.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - `RefreshFirstPersonCarriedItem` updates the preview mesh in front of the camera; currently only swaps static mesh and transforms.
- `Source/LOD/Public/Shop/EMRItemData.h` - First-person mesh offsets/scale used when setting the preview mesh.

### Existing Patterns
- Tube decals are driven by tube state via `UpdateDecalMarkers` and are tied to `UDecalComponent` instances tagged `LabAnalyzerTestDecal`.
- First-person carried preview is a separate `UStaticMeshComponent` attached to the camera and only visible to the local player.

### Terminology
- “Lab Analyzer tube” = `AEMRLabAnalyzerTube`
- “First-person preview mesh” = `FirstPersonCarriedItemMesh` on `AEMRPlayerCharacter`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - expose decal component access + preview decal updates.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - keep abandoned tube test data + shared decal update helper.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add first-person tube decal cache members and helpers.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - build/refresh/clear first-person tube decals during carried item refresh.

### Data Structures
```cpp
// EMRLabAnalyzerTube.h
public:
    void GetTestDecalComponents(TArray<UDecalComponent*>& OutDecals) const;
    void UpdateDecalMarkersForComponents(
        const TArray<UDecalComponent*>& Decals,
        TArray<TObjectPtr<UMaterialInstanceDynamic>>& InOutMIDs);

// EMRPlayerCharacter.h (private)
UPROPERTY(Transient)
TArray<TObjectPtr<UDecalComponent>> FirstPersonTubeDecals;

UPROPERTY(Transient)
TArray<TObjectPtr<UMaterialInstanceDynamic>> FirstPersonTubeDecalMIDs;

UPROPERTY(Transient)
TWeakObjectPtr<AEMRLabAnalyzerTube> CachedPreviewTube;

void RefreshFirstPersonTubeDecals(AEMRLabAnalyzerTube* Tube);
void BuildFirstPersonTubeDecals(AEMRLabAnalyzerTube* Tube);
void ClearFirstPersonTubeDecals();
```

### Implementation Steps
1. In `AEMRLabAnalyzerTube::MarkAbandoned`, keep `RequiredTests` and `CompletedTests` (do not reset) so markers persist; still clear `OwningPatient` and set `bIsAbandoned`.
2. Update `AEMRLabAnalyzerTube::UpdateDecalMarkers` to hide decals only for balance tubes, not for `bIsAbandoned`.
3. Add `GetTestDecalComponents` to return the tube’s cached, tag-filtered decal components (call `CacheTestDecals()` if empty) so the preview can reuse the authoring order.
4. Add `UpdateDecalMarkersForComponents` to apply the existing marker logic to an arbitrary decal array (for preview mesh); refactor `UpdateDecalMarkers` to call this helper for the tube's own decals.
5. In `AEMRPlayerCharacter::RefreshFirstPersonCarriedItem`, after updating `FirstPersonCarriedItemMesh`, call `RefreshFirstPersonTubeDecals` when the carried actor is `AEMRLabAnalyzerTube`, otherwise `ClearFirstPersonTubeDecals`.
6. Implement `RefreshFirstPersonTubeDecals` to rebuild preview decals when the tube changes or decal count differs, then call `UpdateDecalMarkersForComponents` for color/visibility.
7. Implement `BuildFirstPersonTubeDecals` to:
   - Destroy existing preview decals.
   - Clone each tube decal component into a new `UDecalComponent` attached to `FirstPersonCarriedItemMesh`.
   - Copy decal material, size, fade screen size, sort order, and relative transform (relative to the tube static mesh).
   - Set `OnlyOwnerSee` and start hidden.
8. Implement `ClearFirstPersonTubeDecals` to destroy preview decal components and reset caches.

### WorldEvents
- None. This is a local visual update only.

### Critical Constraints
- Placement preview remains unchanged (no decals on placement ghost).
- Balance tubes never show decals.
- Abandoned tubes keep their existing markers (do not clear tests).
- No new assets or blueprint edits.

### Edge Cases
- Tube has no decal components or data table: preview decals should clear and remain hidden.
- Pending tests exceed available decals: retain existing warning log behavior.
- Carried item changes mid-refresh: ensure decals are cleared immediately.
- Tube static mesh component missing: fall back to actor transform for relative decal placement.

### Acceptance Criteria
- First-person preview shows colored markers for pending tests on patient tubes.
- Markers update when tube test state changes.
- Abandoned tubes keep their markers visible in first-person.
- Balance tubes show no markers in first-person.
- Switching items or dropping tube removes markers from view.
- Placement preview remains decal-free.

---

## Assumptions
- [ ] `BP_LabAnalyzerTube` decals are `UDecalComponent`s tagged with `LabAnalyzerTestDecal`.
- [ ] Tube decal transforms are authored relative to the tube static mesh, so copying relative transforms to the preview mesh aligns correctly.
- [ ] `FirstPersonCarriedItemMesh` uses the same static mesh and scale as the tube's world mesh (via item data).
- [ ] `UDecalComponent` properties (material, size, sort order, fade screen size) are safe to copy at runtime and render correctly when attached to the preview mesh.

---

## Rejected Approaches

### Approach: Show the world tube mesh to the owner instead of using the preview mesh
**Tried**: Considered making the carried tube visible to the owning player.
**Failed because**: The project relies on the dedicated first-person preview mesh for carried items; exposing the world tube risks animation/visibility issues and affects other items.

### Approach: Add markers to the placement preview mesh
**Tried**: Considered reusing placement preview for tube markers.
**Failed because**: Requirement explicitly excludes placement preview and the placement preview uses a shared tint material.

---

## Prototype Validation

### Round 1
**Tested**: Prototyped cloning tube decal components onto `FirstPersonCarriedItemMesh` and applying tube marker logic to an arbitrary decal array; also removed abandoned-test resets to keep markers.
**Worked**: Decal components can be discovered via tags, sorted, and their materials/sizes/relative transforms copied to new decal components attached to the preview mesh; marker update logic can be shared.
**Failed**: No runtime or compile validation was performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added shared decal helper methods and preserved test data on `MarkAbandoned`.

### Round 2
**Tested**: Prototyped a helper to expose cached test decals from `AEMRLabAnalyzerTube` for reuse by the preview logic.
**Worked**: Cached decal arrays can be safely surfaced without re-scanning components (using `CacheTestDecals()` when empty).
**Failed**: No runtime or compile validation was performed.
**Wrong Assumptions**: None identified.
**Spec Changes**: Clarified that preview decal discovery should reuse cached decal ordering.

---

## Changelog

### v0
- Initial draft.

### v1
- Added technical specs, assumptions, rejected approaches, and prototype validation round 1.

### v2
- Refined decal discovery to reuse cached decals and added prototype validation round 2.

---

## Blocker
