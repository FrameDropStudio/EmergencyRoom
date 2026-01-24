# Feature: Fix spawn problem

## Status: APPROVED

## Requirements

### Problem
In listen server, patient spawns drift farther away over time; after ~10 spawns, patients appear off the navmesh and do not move to their waiting seat.

### What the Player Can Do
The player can expect every new patient - whether newly created or recycled from the pool - to appear at the correct entry point and proceed to a waiting seat as normal, throughout the session.

### Acceptance Criteria
- Patients spawn at the intended entry point area and remain on the navmesh.
- Two patients may not spawn on the exact same point at the same time, but spawn positions do not drift away over time.
- After many spawn/exit cycles (10+), patients still spawn in valid locations and move to a waiting seat or queue.

### Out of Scope
- Changing spawn pacing or population size.
- Redesigning waiting room seating logic.

### Open Questions
- None (problem and desired behavior are now clear).

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Builds spawn transform and applies spawn offset; seat assignment and MoveToSeat event.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - Acquire/Release/Activate/Deactivate patients; storage location behavior.
- `Source/LOD/Private/Environment/EMRHospitalExit.cpp` - Releases patients back to pool when leaving.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Seat reservation/queueing and seat release events.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.cpp` - Moves patients to seats after spawn.
- `Source/LOD/Private/Environment/EMRPatientEntryPoint.cpp` - Entry point transform for spawns.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Patient pool storage location.

### Existing Patterns
- Spawn subsystem reserves a seat (if available), activates patient, and fires a GameplayEvent to trigger MoveToSeat.
- Patient pool deactivates actors by moving them to a storage location and hiding them, then reactivates on spawn.

### Terminology
- "Patient pool" = inactive patient actors stored off-map for reuse.
- "WaitingRoomManager" = component managing seat reservations and queues.
- "Entry point" = `AEMRPatientEntryPoint` used as spawn origin.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - bound spawn offset selection and reset offset counter with runtime state reset.

### Data Structures
```cpp
// Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp
void UEMRNightShiftSpawnSubsystem::ResetRuntimeState();
FVector UEMRNightShiftSpawnSubsystem::ComputeSpawnOffset() const;
```

```cpp
void UEMRNightShiftSpawnSubsystem::ResetRuntimeState()
{
    BaseAccumulator = 0.f;
    ElapsedSeconds = 0.f;
    PendingSpawnRequests.Reset();
    SpawnSequenceCounter = 0;
    ActivePatientCount = 0;
    SpawnOffsetCounter = 0;
}

FVector UEMRNightShiftSpawnSubsystem::ComputeSpawnOffset() const
{
    if (SpawnOffsetSpacing <= 0.f || SpawnOffsetColumns <= 0)
    {
        return FVector::ZeroVector;
    }

    const int32 MaxSlots = FMath::Max(SpawnOffsetColumns * SpawnOffsetColumns, 1);
    const int32 Index = SpawnOffsetCounter++ % MaxSlots;
    const int32 Column = Index % SpawnOffsetColumns;
    const int32 Row = Index / SpawnOffsetColumns;

    const float OffsetX = static_cast<float>(Row) * SpawnOffsetSpacing;
    const float OffsetY = static_cast<float>(Column) * SpawnOffsetSpacing;

    return FVector(OffsetX, OffsetY, 0.f);
}
```

### Implementation Steps
1. In `ResetRuntimeState()`, reset `SpawnOffsetCounter` to 0 so each night shift starts from the base entry point.
2. In `ComputeSpawnOffset()`, wrap the offset index to a fixed grid size (`SpawnOffsetColumns * SpawnOffsetColumns`) so the offset never drifts farther away.
3. Keep spacing/columns unchanged; only bound the offset index.
4. Playtest in listen server for 15+ spawns to confirm no drift and no off-navmesh spawns.

### WorldEvents
- No new world events. Existing gameplay event `EMRTags::Abilities::MoveToSeat` remains the only spawn-related event triggered.

### Critical Constraints
- Server-authoritative spawning only (no client-side changes).
- Do not alter spawn rates, pool sizing, or waiting room logic.
- Do not introduce new asset dependencies or blueprint changes.
- Spawn offsets must remain bounded to avoid drifting off-navmesh.

### Edge Cases
- `SpawnOffsetColumns <= 0` or `SpawnOffsetSpacing <= 0` must keep returning `FVector::ZeroVector`.
- Extremely large `MaxConcurrentPatients` should not expand the spawn offset range.
- Entry point missing: current fallback behavior remains unchanged.

### Acceptance Criteria
- Spawn positions no longer drift away from the entry point after many spawns.
- Patients remain on navmesh and move to waiting seats after 10+ spawns.
- Two patients do not spawn on the exact same point at the same time.

---

## Assumptions
- [ ] `SpawnOffsetColumns` and `SpawnOffsetSpacing` define a grid that stays on navmesh around the entry point.

---

## Rejected Approaches
### Approach: Reset offset only when active patient count reaches zero
**Tried**: Considered resetting `SpawnOffsetCounter` only when `ActivePatientCount` returns to 0.  
**Failed because**: A long-running session may never reach 0 active patients, allowing the offset to drift indefinitely.  
**Lesson**: The offset index must be bounded every spawn, not only on full reset.

### Approach: Remove spawn offset entirely
**Tried**: Considered disabling offsets and always spawning on the exact entry point.  
**Failed because**: This violates the requirement to avoid two patients spawning at the exact same point simultaneously.  
**Lesson**: Keep offsetting but bound it to a safe finite set.

### Approach: Wrap offsets by `MaxConcurrentPatients`
**Tried**: Considered `SpawnOffsetCounter % ActiveProfile.MaxConcurrentPatients`.  
**Failed because**: If `MaxConcurrentPatients` is large, the grid still grows far enough to push spawns off-navmesh.  
**Lesson**: Offset must be bounded by a fixed grid size independent of max concurrency.

---

## Prototype Validation
### Round 1
**Tested**: Added a bounded offset index in `ComputeSpawnOffset()` and reset `SpawnOffsetCounter` in `ResetRuntimeState()`.  
**Worked**: Offset calculation becomes finite (wraps by `MaxConcurrentPatients`), preventing unbounded drift.  
**Failed**: Not executed in-editor; navmesh proximity not validated in runtime.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added bounded offset logic and reset requirement.

### Round 2
**Tested**: Adjusted the bounded offset index to wrap by a fixed grid (`SpawnOffsetColumns * SpawnOffsetColumns`) and reset the counter on runtime reset.  
**Worked**: Offset range is now capped to a predictable area around the entry point.  
**Failed**: Not executed in-editor; navmesh proximity not validated in runtime.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Updated bounded offset to use fixed grid size instead of max concurrency.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation (round 1).

### v2
- Refined offset bounding to a fixed grid size and added prototype validation (round 2).

---

## Blocker
