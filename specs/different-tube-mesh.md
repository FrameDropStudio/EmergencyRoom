# Feature: Different tube mesh

## Status: APPROVED

## Requirements

### Problem
Players can interact with LabAnalyzer components anytime, which breaks the intended exam flow. Tube spawning and rotor visuals also lack flexibility and polish.

### What the Player Can Do
- The player must first use the machine interaction to begin the LabAnalyzer exam and become seated/locked at the machine.
- Once seated in the LabAnalyzer exam, the player can interact with the machine’s buttons, lid, and tubes as before.
- The player sees tube slots visibly rotate with the machine’s rotor.
- Patient tubes can spawn at multiple predefined spots rather than a single fixed point.

### Acceptance Criteria
- Interacting with LabAnalyzer components is disabled until the player has started the LabAnalyzer exam via machine interaction.
- Starting the LabAnalyzer exam seats/locks the player using the same logic as the XRay exam (but not reusing the XRay seat asset).
- Seat exit behavior mirrors XRay (exit location handling).
- Tube slots rotate with the rotor during spinning.
- Patient tubes spawn at the first available spawn spot from a configured list.
- If all spawn spots are occupied, the tube spawns in a nearby fallback area.
- Existing LabAnalyzer exam behavior (tests, buttons, lid, balance tube logic) continues to work once seated.

### Out of Scope
- Changes to LabAnalyzer test logic, UI, or patient exam queue logic.
- New tube assets or new machine visuals beyond rotation behavior.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - LabAnalyzer machine components, test buttons, tube slot anchor references, and exam start/stop.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Tube spawning, slot assignment, rotor rotation, and interaction logic.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - LabAnalyzer confirm trace (`TryHandleLabAnalyzerButtonSelect`) currently runs without checking exam state.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.cpp` - LabAnalyzer machine GA currently ignores interaction (logs “interaction no longer required”).
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` / `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Seat/lock behavior for XRay exam, including seat mesh and operator attachment.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` - GA_Interact flow that starts/stops XRay and seats operator.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTubeSpawnPoint.h` - Current tube spawn uses world actors (single nearest spawn point).

### Existing Patterns
- XRay uses a gameplay ability triggered by machine interaction to seat/lock the player and start the exam.
- LabAnalyzer tube slots use `TArray<FComponentReference>` for editable component references.
- LabAnalyzer rotor rotation is driven by `RotateRotor()` and applies relative rotation to `CentrifugeRotorMesh`.
- Tubes attach to slot anchors in `AssignTubeToSlot()`; visual rotation depends on anchor hierarchy.

### Terminology
- LabAnalyzer = Lab Analyzer exam machine.
- Tube slots = component anchors used to attach inserted tubes.
- Rotor = `CentrifugeRotorMesh` spinning mesh on the LabAnalyzer.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - add seat/lock components, tube spawn anchor references, replication, helper functions.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - implement seating, spawn anchor selection, rotor slot attachment, and tube lock gating.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.cpp` - handle GA_Interact to start/stop the LabAnalyzer exam.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` - gate tube insert/trash to the seated operator.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - restrict LabAnalyzer confirm input to the active exam machine.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h
UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
TObjectPtr<UStaticMeshComponent> SeatMesh = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
TObjectPtr<UArrowComponent> OperatorLockPoint = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
TObjectPtr<UArrowComponent> OperatorExitPoint = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
TObjectPtr<UArrowComponent> SeatPoint = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
TObjectPtr<UArrowComponent> SeatExitPoint = nullptr;

UPROPERTY(EditAnywhere, Category = "EMR|LabAnalyzer|Seat")
TObjectPtr<USceneComponent> SeatAttachComponent = nullptr;

UPROPERTY(EditAnywhere, Category = "EMR|LabAnalyzer|Seat")
FGameplayTag SeatAnimationTag;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|LabAnalyzer|Components",
    meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.SceneComponent"))
TArray<FComponentReference> TubeSpawnAnchors;

UPROPERTY(EditAnywhere, Category = "EMR|LabAnalyzer|Tube", meta = (ClampMin = "0.0"))
float TubeSpawnOccupancyRadius = 20.0f;

UPROPERTY(EditAnywhere, Category = "EMR|LabAnalyzer|Tube")
FVector TubeSpawnFallbackOffset = FVector(60.0f, 0.0f, 0.0f);

UPROPERTY(ReplicatedUsing = OnRep_SeatMeshYawOffset, VisibleAnywhere, Category = "EMR|LabAnalyzer|State")
float SeatMeshYawOffset = 0.0f;

UFUNCTION()
void OnRep_SeatMeshYawOffset();

void SeatOperator(AEMRPlayerCharacter* Player);
void UnseatOperator(AEMRPlayerCharacter* Player);
void AttachSeatMeshToPlayer(AEMRPlayerCharacter* Player);
void DetachSeatMeshToOriginal();
void UpdateSeatMeshYawFromPlayer();
void ApplySeatMeshYawOffset();

void CacheTubeSpawnAnchors();

UPROPERTY(Transient)
TArray<TWeakObjectPtr<USceneComponent>> CachedTubeSpawnAnchors;
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.cpp
if (AEMRLabAnalyzerMachine* Machine = Cast<AEMRLabAnalyzerMachine>(TriggerEventData->OptionalObject))
{
    if (Machine->GetCurrentOperator() == PlayerCharacter)
    {
        Machine->StopExam(PlayerCharacter, true);
    }
    else
    {
        Machine->TryStartExam(PlayerCharacter);
    }
}
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp
static bool IsLabAnalyzerOperator(AEMRPlayerCharacter* Player, AEMRLabAnalyzerMachine*& OutMachine)
{
    OutMachine = nullptr;
    if (!Player)
    {
        return false;
    }

    UWorld* World = Player->GetWorld();
    if (!World)
    {
        return false;
    }

    for (TActorIterator<AEMRLabAnalyzerMachine> It(World); It; ++It)
    {
        if (It->GetCurrentOperator() == Player)
        {
            OutMachine = *It;
            return true;
        }
    }

    return false;
}

// Gate to the seated operator (machine insert/trash only).
AEMRLabAnalyzerMachine* ActiveMachine = nullptr;
const bool bIsOperator = IsLabAnalyzerOperator(Player, ActiveMachine);
if (!bIsOperator)
{
    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
    return;
}
```

### Implementation Steps
1. **LabAnalyzer seating components**
   - Add seat mesh + operator/seat points on `AEMRLabAnalyzerMachine` (same component setup and seat logic as `AEMRXRayMachine`, but with LabAnalyzer-specific components).
   - Add `SeatAnimationTag` (edit anywhere) so designers can choose the seated animation without reusing XRay assets.
   - Add `SeatMeshYawOffset` replication and seat mesh follow-yaw logic copied from XRay to keep the seat aligned with player yaw.
   - Include required headers in `EMRLabAnalyzerMachine.cpp` (`Components/ArrowComponent.h`, `Interfaces/EMRSeatedAnimationInterface.h`, `GameFramework/CharacterMovementComponent.h`).

2. **Start/stop exam seating flow**
   - In `AEMRLabAnalyzerMachine::TryStartExam`, call `SeatOperator(Player)` before `Client_BeginLabAnalyzerExam`.
   - In `StopExam`, call `UnseatOperator(Player)` before clearing the operator.
   - Do not clear `CurrentOperator` in `HandleSpinCompleted`; only clear in `StopExam` to keep the operator locked until they exit.

3. **Tube spawn anchors**
   - Add `TubeSpawnAnchors` (component references) and `CachedTubeSpawnAnchors`.
   - Update `GetSpawnPointTransform`:
     - If `TubeSpawnAnchors` is set, iterate in order and pick the first anchor that is not occupied.
     - Occupied check: any `AEMRLabAnalyzerTube` within `TubeSpawnOccupancyRadius`.
     - If all occupied, spawn using machine transform plus `TubeSpawnFallbackOffset`.
     - If `TubeSpawnAnchors` is empty, retain the existing world `AEMRLabAnalyzerTubeSpawnPoint` fallback.

4. **Rotor-following tube slots**
   - In `CacheTubeSlotAnchors`, if `CentrifugeRotorMesh` exists, reattach each anchor to the rotor mesh with `KeepWorldTransform`.
   - This makes inserted tubes rotate with the rotor.

5. **Input gating for buttons**
   - In `AEMRPlayerCharacter::TryHandleLabAnalyzerButtonSelect`, early out unless `ActiveLabAnalyzerMachine` is valid.
   - When processing trace hits, ignore LabAnalyzer components if they are not owned by `ActiveLabAnalyzerMachine`.
   - In `AEMRLabAnalyzerMachine::HandleStartButtonPressed`, `HandleLidTogglePressed`, and `HandleTestButtonPressed`, ignore input from players who are not `CurrentOperator`.

6. **Tube interaction gating**
    - In `UEMRGameplayAbility_UseLabAnalyzerTube`, reject tube insert/trash when the player is not the current LabAnalyzer operator.
    - For trash interactions, find any `AEMRLabAnalyzerMachine` in the world where `GetCurrentOperator() == Player` to validate the seated state.
    - When the target is a LabAnalyzer machine, also require `Machine->GetCurrentOperator() == Player` (to prevent interacting with a different machine).
    - Update `AEMRLabAnalyzerMachine::UpdateTubeInteractionLocks` to also lock/unlock spawned tubes based on operator presence (locked when no operator or while spinning/lid closed).
    - When spawning patient tubes or balance tubes, initialize their interaction lock based on `CurrentOperator.IsValid()`.
    - Add `EngineUtils.h` include in `EMRGameplayAbility_UseLabAnalyzerTube.cpp` for `TActorIterator`.

### WorldEvents
- No new events. Use existing GameplayAbility events:
  - `EMRTags::Machine::LabAnalyzer` (GA_Interact start/stop).
  - `EMRTags::Event::LabAnalyzer::UseTube` (tube insert/trash).

### Critical Constraints
- All seating, locking, and tube spawning logic must run on the server (`HasAuthority()`); clients only receive replicated state and input mappings.
- Do not modify LabAnalyzer test logic, exam queue logic, or UI widgets.
- Use component references (`FComponentReference`) for editable anchors; avoid hard-coded asset references.
- Any new editor-exposed UPROPERTY must be under the `EMR` parent category (e.g., `EMR|LabAnalyzer|Seat`).

### Edge Cases
- No `TubeSpawnAnchors` configured: fallback to nearest `AEMRLabAnalyzerTubeSpawnPoint` or machine transform.
- All spawn anchors occupied: spawn at fallback offset near the machine.
- Missing seat components: fall back to `OperatorLockPoint` or root, but still seat/lock player.
- Rotor mesh missing: skip anchor reattachment and keep current behavior.
- Second player attempts to start exam while operator seated: reject without seating.

### Acceptance Criteria
- Player must interact with the LabAnalyzer machine first to start the exam and become seated/locked.
- After seating, LabAnalyzer buttons, lid, and tube interactions work as before.
- Tube slots visibly rotate with the rotor when spinning.
- Tubes spawn at the first available anchor; fallback spawn occurs only when all anchors are occupied.
- Exiting the exam unseats the player and restores movement.

---

## Assumptions
- [ ] LabAnalyzer machine Blueprints will be updated to place `SeatMesh`, `SeatPoint`, `SeatExitPoint`, and `TubeSpawnAnchors` in the desired order.
- [ ] `CentrifugeRotorMesh` exists on all LabAnalyzer machines that should rotate tube slots.
- [ ] `EMRGameplayAbility_Interact` triggers `EMRGameplayAbility_LabAnalyzerMachine` with `OptionalObject` set to the machine actor.
- [x] LabAnalyzer tube slots are already configured via `FComponentReference` arrays (validated in existing code).
- [x] XRay seating logic (seat mesh yaw offset replication) is a stable pattern to copy (validated by code review).

---

## Rejected Approaches

### Approach: Keep using only world `AEMRLabAnalyzerTubeSpawnPoint` actors
**Tried**: Reviewed existing nearest-spawn logic via `CacheSpawnPoint`.  
**Failed because**: Requirement calls for per-machine ordered spawn spots using component references.  
**Lesson**: Spawn locations should be owned by the machine actor for deterministic placement.

### Approach: Client-only gating for LabAnalyzer interactions
**Tried**: Considered only checking `ActiveLabAnalyzerMachine` locally.  
**Failed because**: Tube usage and machine events are server-authoritative; server-side gating is required.  
**Lesson**: Enforce seated/operator checks on server-side ability execution.

---

## Prototype Validation

### Round 1
**Tested**: Added LabAnalyzer seat components + seat yaw follow, tube spawn anchor selection, and rotor-attached tube slot anchors (prototype in `EMRLabAnalyzerMachine.h/.cpp`).  
**Worked**: Integration points are feasible; XRay seat logic ports cleanly into LabAnalyzer machine structure.  
**Failed**: No compile run performed; requires build to verify includes and symbols.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Clarified need to keep `CurrentOperator` until `StopExam` to preserve seating state.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation notes.

### v2
- Refined tube interaction gating, server-side button checks, and added required includes/initial lock details.

---

## Blocker
