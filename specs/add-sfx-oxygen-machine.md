# Feature: add-sfx-oxygen-machine

## Status: APPROVED

## Requirements

### Problem
Players currently get limited audio feedback during oxygen-mask interaction and treatment flow, so key moments (pick up, put down, treatment running, treatment completion) are less clear and less satisfying.

### What the Player Can Do
- The player can hear a local SFX when they pick up the oxygen mask.
- The player can hear a local SFX when they put the oxygen mask down, whether they put it on a patient or return it to the machine.
- All nearby players can hear a continuous global oxygen-treatment loop while treatment is actively occurring.
- All nearby players can hear a global completion SFX when oxygen treatment finishes successfully.

### Acceptance Criteria
- Picking up the oxygen mask triggers exactly one local pickup SFX for the interacting player.
- Putting down the oxygen mask on a patient triggers exactly one local put-down SFX for the interacting player.
- Returning the oxygen mask to the machine triggers exactly one local put-down SFX for the interacting player.
- While oxygen treatment is active, a continuous world-space treatment loop plays and remains active for the full treatment duration.
- The treatment loop stops when treatment is no longer active.
- A global completion SFX plays only on successful oxygen treatment completion.
- No completion SFX plays for canceled or interrupted treatment.
- Existing oxygen gameplay logic and validity checks remain unchanged (only audio feedback is added/updated).
- No duplicate SFX triggers occur for a single interaction action.

### Out of Scope
- Changing oxygen treatment gameplay rules, timings, or validation.
- UI/VFX changes.
- Audio-mixing menu/system redesign.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - Declares oxygen machine treatment state and key transitions where global treatment audio can be tied.
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - Implements authoritative treatment start/complete/cancel flow and mask attach logic.
- `Source/LOD/Public/Interaction/EMROxygenMask.h` - Defines oxygen mask states (`AtMachine`, `Carried`, `AttachedToPatient`) relevant for pickup/put-down moments.
- `Source/LOD/Private/Interaction/EMROxygenMask.cpp` - Handles mask state transitions and return/attach behavior where local put-down behavior is observable.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - Carry system API used by oxygen mask pickup/drop interactions.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Current local interaction SFX trigger path (`NotifyCarrierLocalItemInteractionSound`) on carry attach/drop.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares client RPCs used for local interaction audio playback.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implements `Client_PlayItemInteractionSound` (`PlaySound2D`) and other player-local SFX RPC patterns.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Reference pattern for machine-owned audio component + replicated state-driven playback.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Reference implementation of looped machine audio synchronized via replicated state and client-side playback.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Reference pattern for machine audio properties and one-shot world SFX configuration.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Reference implementation for world-space SFX (`PlaySoundAtLocation`) and replicated loop control.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Base class for carryable clinic items and shared interaction audio contract.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Current item data usage path for interaction sounds.

### Existing Patterns
- Local item interaction SFX is sent from server to the carrying player through client RPC and played with `PlaySound2D`.
- World/machine SFX commonly uses machine-owned audio components for loops, with replicated booleans controlling client playback (`OnRep` -> refresh playback).
- One-shot machine feedback often plays at actor location via `PlaySoundAtLocation`.
- Multiplayer authoritative machine logic stays in machine actor/server GAS path, while clients only play replicated feedback.

### Terminology
- "Put mask on player" in code corresponds to attaching the mask to a patient (`AttachedToPatient` state).
- "Put mask on machine" corresponds to returning it to machine home anchor (`AtMachine` state).
- "Treatment occurring" corresponds to machine `bTreatmentActive` being true.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Shop/EMRItemActor.h`
- `Source/LOD/Private/Interaction/EMRItemActor.cpp`
- `Source/LOD/Public/Interaction/EMROxygenMask.h`
- `Source/LOD/Private/Interaction/EMROxygenMask.cpp`
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h`
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Public/Interaction/EMROxygenMachine.h`
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp`

### Data Structures

```cpp
// Source/LOD/Public/Shop/EMRItemActor.h
class USoundBase;

class LOD_API AEMRItemActor : public AActor, public IEMRInteractableInterface
{
    ...
public:
    virtual USoundBase* GetPickupInteractionSound() const;
    virtual USoundBase* GetPutDownInteractionSound() const;
    ...
};
```

```cpp
// Source/LOD/Public/Interaction/EMROxygenMask.h
class USoundBase;

class LOD_API AEMROxygenMask : public AEMRItemActor
{
    ...
public:
    virtual USoundBase* GetPickupInteractionSound() const override;
    virtual USoundBase* GetPutDownInteractionSound() const override;

protected:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Audio")
    TObjectPtr<USoundBase> PickupLocalSound = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Audio")
    TObjectPtr<USoundBase> PutDownLocalSound = nullptr;
    ...
};
```

```cpp
// Source/LOD/Public/Interaction/EMRCarryableComponent.h
class LOD_API UEMRCarryableComponent : public UActorComponent
{
    ...
private:
    void NotifyCarrierLocalItemInteractionSound(bool bPickup) const;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(Client, Reliable)
void Client_PlayItemInteractionSound(AEMRItemActor* ItemActor, bool bPickup);
```

```cpp
// Source/LOD/Public/Interaction/EMROxygenMachine.h
class UAudioComponent;
class USoundBase;

class LOD_API AEMROxygenMachine : public AActor, public IEMRInteractableInterface
{
    ...
protected:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Oxygen|Audio")
    TObjectPtr<UAudioComponent> TreatmentLoopAudioComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Audio")
    TObjectPtr<USoundBase> TreatmentLoopSound = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Audio", meta = (ClampMin = "0.0"))
    float TreatmentLoopFadeInSeconds = 0.08f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Audio", meta = (ClampMin = "0.0"))
    float TreatmentLoopFadeOutSeconds = 0.15f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Audio", meta = (ClampMin = "0.0"))
    float TreatmentLoopHearRadius = 1500.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Audio")
    TObjectPtr<USoundBase> TreatmentCompletedSound = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_TreatmentActive)
    bool bTreatmentActive = false;

private:
    UFUNCTION()
    void OnRep_TreatmentActive();

    UFUNCTION(NetMulticast, Reliable)
    void Multicast_PlayTreatmentCompletedSound();

    void SetTreatmentActive(bool bNewActive);
    void RefreshTreatmentLoopAudioPlayback();
    ...
};
```

### Implementation Steps
1. Extend `AEMRItemActor` with two virtual selectors (`GetPickupInteractionSound`, `GetPutDownInteractionSound`) that both default to existing `ItemData->GetInteractionSound()` behavior.
2. Override those selectors in `AEMROxygenMask` and add editor-assigned per-mask local SFX properties (`PickupLocalSound`, `PutDownLocalSound`) under `EMR|Oxygen|Audio`.
3. Update carryable local feedback plumbing in `UEMRCarryableComponent`:
   - call `NotifyCarrierLocalItemInteractionSound(true)` after successful carry attach;
   - call `NotifyCarrierLocalItemInteractionSound(false)` on drop;
   - forward the pickup/drop flag through player RPC.
4. Update `AEMRPlayerCharacter::Client_PlayItemInteractionSound` signature to include `bool bPickup` and resolve sound by calling the new item virtual selector before `PlaySound2D`.
5. Add machine-owned oxygen treatment loop audio in `AEMROxygenMachine`:
   - create `TreatmentLoopAudioComponent` and configure attenuation in `BeginPlay`;
   - refresh playback in `BeginPlay`, `OnRep_TreatmentActive`, and when treatment state changes.
6. Convert oxygen treatment state writes to `SetTreatmentActive(...)` and ensure these transitions occur only in existing authoritative flow:
   - set `true` only on successful `TryAttachMaskToPatient` server path;
   - set `false` in complete/cancel paths;
   - call `ForceNetUpdate()` when the value changes so remote clients receive loop state quickly.
7. Add a `NetMulticast` completion cue method and call it only from `HandleTreatmentComplete` after successful treatment completion; do not call it from `CancelTreatment`.
8. Keep all existing oxygen validations, treatment timing, and machine/mask state rules unchanged.
9. Perform full project build and then assign sounds in oxygen machine/mask assets for runtime verification.

### WorldEvents
- No new gameplay tags or GameplayEvents are introduced.
- No authoritative state mutation is moved to clients.
- Cross-system signals introduced/updated:
  - **Publisher**: `UEMRCarryableComponent` (server), **Subscriber**: owning `AEMRPlayerCharacter` client via `Client_PlayItemInteractionSound(Item, bPickup)`.
  - **Publisher**: `AEMROxygenMachine` authoritative state replication (`bTreatmentActive`), **Subscriber**: all clients via `OnRep_TreatmentActive` audio refresh.
  - **Publisher**: `AEMROxygenMachine` server, **Subscriber**: all peers via `Multicast_PlayTreatmentCompletedSound` one-shot world SFX.

### Critical Constraints
- Gameplay authority remains server-side for oxygen treatment and mask attach decisions.
- UI/client code must not mutate treatment state; client audio is read-only feedback from replicated state or RPC.
- Completion SFX is emitted only on successful completion path (`HandleTreatmentComplete`) and never on cancellation.
- Treatment loop must represent the current replicated treatment state (`bTreatmentActive`) and stop when treatment ends.
- Added editor-exposed properties must stay under `EMR` category tree.
- No hard-coded actor lookups by name; use existing direct refs (`MaskActor`, `OwningMachine`, `CurrentCarrierActor`).

### Edge Cases
- Oxygen mask local audio properties are unassigned: fallback to generic item interaction sound from `ItemData`.
- Carry attach/drop fails before final state transition: no local SFX should play.
- Dedicated server: audio playback functions should no-op for local playback paths.
- Treatment auto-cancel (patient leaves, etc.): treatment loop stops and completion one-shot is not played.
- Instant treatment completion (zero delay): loop may start and stop quickly, but completion one-shot still plays once.
- Listen server: host should hear global world SFX the same as clients.

### Acceptance Criteria
- Oxygen mask can use distinct local pickup and put-down sounds without changing other items.
- Interacting player hears pickup when taking mask in hand.
- Interacting player hears put-down when placing mask on patient or returning it to machine.
- Nearby players hear a continuous oxygen treatment loop while `bTreatmentActive` is true.
- Global treatment completion SFX plays exactly once on successful completion and never on cancel/interruption.
- Existing oxygen gameplay success/failure and timing behavior remain unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Extending item interaction audio RPC with `bool bPickup` compiles cleanly with existing carryable flow.
- [x] Virtual sound selectors on `AEMRItemActor` with oxygen-mask overrides are compile-feasible and keep non-oxygen fallback behavior.
- [x] Replicated `bTreatmentActive` + `OnRep` loop refresh is compile-feasible for oxygen machine.
- [x] NetMulticast completion one-shot constrained to `HandleTreatmentComplete` is compile-feasible.
- [x] Forcing net update when treatment state toggles is compile-feasible and keeps the loop-state delivery explicit.
- [ ] Oxygen mask and oxygen machine blueprint assets will be updated to assign new sound references.
- [ ] Final attenuation/fade values for treatment loop will need runtime tuning in-editor.

## Rejected Approaches

### Approach: Reuse single generic item interaction sound for both pickup and put-down
**Tried**: Keep current `ItemData->InteractionSound` only and trigger at both attach/drop.  
**Failed because**: Requirement explicitly needs distinct pickup vs put-down oxygen mask feedback.  
**Lesson**: Keep generic default, but add an item-level override contract for oxygen mask.

### Approach: Drive treatment loop with repeated multicast one-shots
**Tried**: Broadcast one-shot loop chunks at intervals from server.  
**Failed because**: Unnecessary network spam and poor audio continuity compared with local component loop controlled by replicated state.  
**Lesson**: Replicate treatment-active state and let each client manage local loop playback.

## Prototype Validation

### Round 1
**Tested**: Temporary code prototype in `EMRItemActor`, `EMROxygenMask`, `EMRCarryableComponent`, `EMRPlayerCharacter`, and `EMROxygenMachine` implementing split pickup/put-down local audio routing plus replicated machine loop + completion multicast.  
**Worked**: Targeted Rider build succeeded for all touched files. Signature change for `Client_PlayItemInteractionSound` and oxygen machine audio/replication hooks compiled together without module changes.  
**Failed**: No PIE/runtime validation in this environment; sound assignment/tuning not validated.  
**Wrong Assumptions**: None invalidated in compile prototype.  
**Spec Changes**: Kept item-level virtual audio selector approach and replicated treatment-loop design as baseline implementation plan.

### Round 2
**Tested**: Fresh oxygen-machine-only prototype pass validating replicated treatment loop state (`ReplicatedUsing` + `OnRep`), `NetMulticast` completion one-shot, and explicit `ForceNetUpdate` when treatment loop state toggles.  
**Worked**: Targeted Rider build for oxygen machine header/cpp succeeded; no additional module dependencies were required.  
**Failed**: No runtime attenuation/fade behavior validation in this environment.  
**Wrong Assumptions**: Assuming replication timing would always be immediate enough without explicit net update was weak for feedback responsiveness.  
**Spec Changes**: Added explicit requirement that treatment-state transitions should force a network update when toggled to keep loop feedback responsive on clients.

## Changelog
- v0.1: Added initial Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- v0.2: Added Round 2 oxygen-loop replication validation and required explicit net update on treatment loop state transitions.
- v0.1-note: `specs/README.md` was not found in repository; format follows existing specs in this repo.
