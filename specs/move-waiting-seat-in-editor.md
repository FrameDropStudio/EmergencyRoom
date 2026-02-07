# Feature: Move waiting seat in editor

## Status: APPROVED

## Requirements

### Problem
The hospital reception setup does not match the intended scene composition because the first waiting seat instance is not positioned on top of the reception desk near the monitor.

### What the Player Can Do
The level designer can open the hospital level and see the specific waiting seat actor named `BP_WaitingSeat` (the first one) placed on top of the reception desk beside the monitor, so the environment layout reads correctly during play.

### Acceptance Criteria
- In the `Hospital1` level, the actor instance named `BP_WaitingSeat` is positioned on top of the reception desk next to the monitor.
- Other waiting seat instances are not moved.
- The moved seat keeps a valid, stable transform after saving and reopening the level.
- The change is limited to placement/layout behavior (no new gameplay behavior added).

### Out of Scope
- Moving any `BP_WaitingSeat` actor other than the one explicitly named `BP_WaitingSeat`.
- Creating new seat blueprints or desk assets.
- Changing waiting-seat reservation/gameplay logic.
- Broader reception area art pass beyond this placement.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Content/EmergencyRoom/Maps/Hospital1.umap` - The target level where the specific actor instance must be moved.
- `Content/EmergencyRoom/Gameplay/WaitingRoom/BP_WaitingSeat.uasset` - Blueprint class for the actor instance to reposition.
- `Content/EmergencyRoom/Gameplay/WaitingRoom/BP_WaitingSeat1.uasset` - Alternate seat Blueprint; useful to avoid moving the wrong instance.
- `Content/EmergencyRoom/Maps/_GENERATED/Zepae/ReceptionDesk_2E562217.uasset` - Reception desk-related asset used as placement reference context.

### Existing Patterns
- Scene placement changes for props/actors are map/editor transform changes, not C++ logic changes.
- Waiting-seat gameplay systems already exist in C++ and are decoupled from simple editor transform adjustments.

### Terminology
- `Hospital1`: Main target map for this change.
- `BP_WaitingSeat`: The specific first seat instance to move.
- `ReceptionDesk`: Desk prop in the reception area used as the placement reference.

## Technical Specs

### Affected Files
- `Content/EmergencyRoom/Maps/Hospital1.umap`
  - Update only the transform of the actor labeled `BP_WaitingSeat`.
- `specs/move-waiting-seat-in-editor.md`
  - Track planning, prototype validation, assumptions, and review state.

### Data Structures
No C++ runtime data structures, classes, or function signatures are changed for this feature.

```cpp
// No C++ additions or modifications are required.
```

### Implementation Steps
1. Validate editor connectivity and open the target map.
   - Use `ue_ping`.
   - Open `/Game/EmergencyRoom/Maps/Hospital1`.
2. Resolve actors by exact editor label.
   - Target seat: label exactly `BP_WaitingSeat` (must resolve to a single actor).
   - Anchor desk: label exactly `ReceptionDesk`.
   - Reference monitor: label exactly `BP_Machine_Reception2`.
3. Compute and apply target transform.
   - Read monitor world location `M`.
   - Read desk bounds top surface Z as `DeskTopZ = DeskBoundsOrigin.Z + DeskBoundsExtent.Z`.
   - Set seat location to:
     - `X = M.X - 55.0`
     - `Y = M.Y + 95.0`
     - `Z = DeskTopZ`
   - Keep the existing seat rotation unchanged.
4. Verify only intended actor changed.
   - Re-query seat actors and ensure label `BP_WaitingSeat` has updated transform.
   - Ensure other `BP_WaitingSeat*` labels keep their original transforms.
5. Persist and validate.
   - Save the map.
   - Reopen `/Game/EmergencyRoom/Maps/Hospital1`.
   - Re-read `BP_WaitingSeat` transform and confirm values persist.

### WorldEvents
- None. This change is editor/map placement only and does not introduce gameplay event dispatch changes.

### Critical Constraints
- Move only the actor with exact label `BP_WaitingSeat`.
- Do not modify any C++ gameplay logic or Blueprint class logic.
- Do not change other waiting seat actors.
- Do not introduce hard-coded runtime logic; this is a one-time editor map transform update.

### Edge Cases
- If `BP_WaitingSeat` label resolves to zero or multiple actors, stop and mark blocker.
- If `ReceptionDesk` or `BP_Machine_Reception2` cannot be found, stop and mark blocker.
- If map save/reopen does not preserve transform, stop and mark blocker.
- If final visual placement is still off from user intent, allow a follow-up offset adjustment pass without changing scope.

### Acceptance Criteria
- Actor labeled `BP_WaitingSeat` is repositioned on top of reception desk next to monitor in `Hospital1`.
- No other waiting seat actor transform is modified.
- Transform survives save + reopen of `Hospital1`.
- C++ build passes with no required code changes.

## Assumptions
<!-- Developer validates during implementation -->
- [x] There is exactly one actor with label `BP_WaitingSeat` in `Hospital1`.
- [x] `ReceptionDesk` and `BP_Machine_Reception2` labels are present in `Hospital1` and can be used as anchors.
- [x] Setting seat Z to the desk top surface (`BoundsOrigin.Z + BoundsExtent.Z`) is a feasible top-of-desk placement baseline.
- [ ] The user will accept the first offset pair `(-55, +95)` from monitor center as "besides the monitor" without additional adjustment.
- [ ] `specs/README.md` exists for template guidance (file missing in repository; current spec follows existing local spec conventions instead).

## Rejected Approaches

### Approach: Seat Bounds Bottom Alignment
**Tried**: Derived seat bottom from actor bounds (`Origin.Z - Extent.Z`) and set seat location Z to keep this bottom on desk top.
**Failed because**: `BP_WaitingSeat` bounds include non-seat geometry/extents, causing a large vertical overshoot (~43.6 units above desk top in prototype).
**Lesson**: Use actor pivot-based placement for this asset; actor bounds are not a reliable physical base proxy.

## Prototype Validation

### Round 1
**Tested**: In-editor actor lookup by exact label (`BP_WaitingSeat`, `ReceptionDesk`, `BP_Machine_Reception2`), candidate transform computation, temporary transform apply/revert.
**Worked**: Exact actor identification is stable; anchor actors are present; pivot-based target transform applies cleanly and can be reverted safely.
**Failed**: Bounds-bottom-based vertical alignment strategy produced an incorrect Z result.
**Wrong Assumptions**: Assumed seat actor bounds reflected seat physical base.
**Spec Changes**: Switched vertical placement rule to desk-top Z with seat pivot; documented rejected bounds approach and explicit anchor labels.

### Round 2
**Tested**: Fresh spec read, desk-footprint containment for target XY, and transform-isolation check across all `BP_WaitingSeat*` actors during a temporary move.
**Worked**: Proposed target XY lies inside desk bounds; only actor label `BP_WaitingSeat` changed during prototype; revert restored original state.
**Failed**: No new failures.
**Wrong Assumptions**: None.
**Spec Changes**: Added explicit validation step to ensure only `BP_WaitingSeat` transform changes.

## Changelog
- v0.1 (Architect Round 1)
  - Added full Technical Specs for editor-only seat repositioning flow.
  - Added Assumptions with validated/unvalidated split.
  - Added Prototype Validation Round 1 and a rejected approach.
- v0.2 (Architect Round 2)
  - Revalidated target transform logic with isolation checks.
  - Confirmed XY target is inside desk footprint.
