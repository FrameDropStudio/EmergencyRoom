# Feature: Oxygen machine treatment

## Status: APPROVED

## Requirements

### Problem
Players need a clear, cooperative-safe way to administer oxygen therapy using an oxygen machine and mask, without conflicting interactions between players.

### What the Player Can Do
- See an oxygen machine with a visible mask at rest; a cable visually connects the mask to the machine.
- Use the interact ability on the machine to enter a “move-with-player” mode so the machine follows them; use interact again or cancel to stop moving it.
- While moving the machine, the player’s movement speed is reduced by a configurable 50% (editable variable).
- When not interacting with the machine, use confirm on the mask to take it into their hand.
- While holding the mask, use confirm on a patient’s face to attach it; only face placement within a small tolerance succeeds.
- Use cancel to return the mask to its home position on the machine (only when the mask is not on a patient).
- When the mask is attached to a patient, the oxygen treatment runs for a duration scaled by nightshift difficulty.
- The mask is removed automatically when treatment completes; players cannot remove it manually once attached.

### Acceptance Criteria
- The mask is visible on the machine when idle, and the cable visually connects the machine to the mask (and updates while the mask is moved/attached).
- Interact toggles machine follow mode on/off; cancel always exits follow mode.
- While in move mode, the operator’s movement is slowed by the configured editable percentage (default 50%).
- Confirm on the mask picks it up into the player’s hand; confirm on the patient face attaches the mask if within tolerance.
- The player must not be interacting with the machine to pick the mask; if they are moving the machine they must stop first (interact or cancel).
- The machine is not interactable by anyone while a player is holding the mask.
- Mask cannot be placed anywhere else; invalid placement attempts do not move the mask.
- Cancel returns the mask to the machine when the player is holding it; once attached to a patient, cancel does nothing.
- When attached, the treatment timer starts and completes based on the configured difficulty-scaled duration.
- Treatment timer always completes even if the patient no longer needs oxygen mid-treatment.
- Interaction locks prevent conflicts:
  - If a player is moving the machine, no other players can interact with the machine.
  - If a player is using the mask (holding or placing it), no other players can move the machine.
  - If a player is holding the mask, they cannot interact with or move the machine.

### Out of Scope
- New UI screens or HUD elements beyond existing interaction feedback.
- Changes to patient vitals or oxygen saturation mechanics beyond marking the oxygen treatment as complete.
- New failure states or penalties unless already part of existing treatment systems.

### Open Questions
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - IV stand actor structure (interactable machine, operator lock points, tube end socket, patient mesh resolution).
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - UCableComponent setup/attachment and treatment completion timer using DifficultyTuning + nightshift difficulty.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - confirm/cancel input routing for machine interactions (e.g., IV stand).
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` and `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - fixed-placement carryable item pattern (patient folder).
- `Source/LOD/Public/Interaction/EMRFixedPlacementComponent.h` and `Source/LOD/Private/Interaction/EMRFixedPlacementComponent.cpp` - anchor transform used for “return to home” behavior.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` and `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - pick/place ability flow and how fixed-placement items auto-return.
- `Source/LOD/Public/Interaction/EMRTreatmentBed.h` - patient mesh resolution (name/tag) and bed ownership; likely where patient face socket lives.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - existing difficulty-scaled treatment timing (IV stand uses `GetIntravenousMedicationCompletionDelay`).
- `Source/LOD/Public/GAS/EMRTags.h` and `Source/LOD/Private/GAS/EMRTags.cpp` - treatment/machine tags; oxygen treatment tag already defined.

### Existing Patterns
- Machines are interactable actors with `UEMRInteractableComponent` tags; `AEMRIntravenousMedicationStand` shows how to toggle operator state and use a cable to a socketed mesh.
- Fixed placement items (patient folder) use `UEMRFixedPlacementComponent` + carryable component; pick/place abilities snap back to an anchor.

### Terminology
- “Treatment bed” = `AEMRTreatmentBed` (patient ownership + mesh resolution).
- “IV stand” = `AEMRIntravenousMedicationStand` (reference for cable + difficulty-scaled treatment timer).

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h` - add machine tag for oxygen machine.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define oxygen machine gameplay tag.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - add difficulty-scaled oxygen treatment duration accessor and data field.
- `Source/LOD/Private/Data/EMRDifficultyTuningData.cpp` - (if needed) update asset type helpers only if new logic is required.
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - new oxygen machine actor (movement + mask + cable + treatment timer).
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - oxygen machine implementation.
- `Source/LOD/Public/Interaction/EMROxygenMask.h` - new oxygen mask actor (carryable + machine linkage).
- `Source/LOD/Private/Interaction/EMROxygenMask.cpp` - oxygen mask implementation.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_OxygenMachine.h` - new machine interaction ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_OxygenMachine.cpp` - toggles move mode on interact.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UseOxygenTreatment.h` - new mask use ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOxygenTreatment.cpp` - validates patient/tolerance, attaches mask, starts timer.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - track active oxygen machine + RPCs for cancel/return.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - confirm/cancel routing for oxygen machine + mask return.
- `Content/` (assets) - oxygen machine BP, mask item data asset, input bindings/ability grants, sockets on meshes.

### Data Structures
```cpp
// EMRTags.h
namespace EMRTags
{
    namespace Machine
    {
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Oxygen);
    }
}

// EMRDifficultyTuningData.h
UCLASS(BlueprintType)
class LOD_API UEMRDifficultyTuningData : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetOxygenTreatmentCompletionDelay(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return OxygenTreatmentCompletionDelaySeconds.GetValue(Difficulty, 0.0f);
    }

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap OxygenTreatmentCompletionDelaySeconds;
};

UENUM(BlueprintType)
enum class EEMROxygenMaskState : uint8
{
    AtMachine,
    Carried,
    AttachedToPatient
};

// EMROxygenMask.h
UCLASS()
class LOD_API AEMROxygenMask : public AEMRItemActor
{
    GENERATED_BODY()

public:
    AEMROxygenMask();

    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual bool IsInteractableEnabled_Implementation() const override;
    virtual bool Pickup(USkeletalMeshComponent* HandMesh) override;

    void AttachToMachineHome();
    void AttachToPatient(USkeletalMeshComponent* PatientMesh, const FName& SocketName,
                         const FTransform& RelativeOffset);
    void ReturnToMachine();

    bool IsMaskCarried() const;
    bool IsMaskAttached() const { return MaskState == EEMROxygenMaskState::AttachedToPatient; }

    UPROPERTY(EditInstanceOnly, Category = "EMR|Oxygen")
    TObjectPtr<class AEMROxygenMachine> OwningMachine = nullptr;

protected:
    UPROPERTY(ReplicatedUsing = OnRep_MaskState)
    EEMROxygenMaskState MaskState = EEMROxygenMaskState::AtMachine;

    UFUNCTION()
    void OnRep_MaskState();
};

// EMROxygenMachine.h
UCLASS()
class LOD_API AEMROxygenMachine : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMROxygenMachine();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // IEMRInteractableInterface
    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

    void TryStartMove(AEMRPlayerCharacter* Player);
    void StopMove(AEMRPlayerCharacter* Player);
    void ToggleMove(AEMRPlayerCharacter* Player);

    bool TryAttachMaskToPatient(AEMRPlayerCharacter* Player, AEMRPatient* Patient,
                                const FHitResult& HitResult);
    void HandleTreatmentComplete();

    bool IsMoving() const { return CurrentMover != nullptr; }
    bool IsMaskInUse() const;

protected:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Oxygen|Components")
    TObjectPtr<UStaticMeshComponent> MachineMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Oxygen|Components")
    TObjectPtr<USceneComponent> MaskHomeAnchor = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Oxygen|Components")
    TObjectPtr<UCableComponent> MaskCable = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Oxygen|Components")
    TObjectPtr<UEMRInteractableComponent> InteractableComponent = nullptr;

    UPROPERTY(EditInstanceOnly, Category = "EMR|Oxygen")
    TObjectPtr<AEMROxygenMask> MaskActor = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Patient")
    FName PatientMeshComponentName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Patient")
    FName PatientMeshComponentTag = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Mask")
    FName PatientMaskSocketName = TEXT("oxygen_mask_socket");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Mask")
    FTransform MaskAttachOffset = FTransform::Identity;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Mask")
    FName MaskCableSocketName = TEXT("mask_cable_socket");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Mask", meta = (ClampMin = "0.0"))
    float MaskPlacementToleranceRadius = 8.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float MoveSpeedMultiplier = 0.5f;

    UPROPERTY(Replicated)
    TObjectPtr<AEMRPlayerCharacter> CurrentMover = nullptr;

    UPROPERTY(Replicated)
    TObjectPtr<AEMRPatient> CurrentPatient = nullptr;

    UPROPERTY(Replicated)
    bool bTreatmentActive = false;

private:
    void UpdateMaskCable();
    void StartTreatmentTimer();
    void ClearTreatmentTimer();
    USkeletalMeshComponent* ResolvePatientMeshFor(const AEMRPatient* Patient) const;
    bool DoesPatientNeedOxygen(const AEMRPatient* Patient) const;
    bool IsPatientLeaving(const AEMRPatient* Patient) const;

    FTimerHandle TreatmentTimerHandle;
    FTransform MoveRelativeOffset = FTransform::Identity;
    float CachedMoverMaxWalkSpeed = 0.0f;
};

// EMRGameplayAbility_OxygenMachine.h
UCLASS()
class LOD_API UEMRGameplayAbility_OxygenMachine : public UEMRGameplayAbility
{
    GENERATED_BODY()
public:
    UEMRGameplayAbility_OxygenMachine();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
};

// EMRGameplayAbility_UseOxygenTreatment.h
UCLASS()
class LOD_API UEMRGameplayAbility_UseOxygenTreatment : public UEMRGameplayAbility
{
    GENERATED_BODY()
public:
    UEMRGameplayAbility_UseOxygenTreatment();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
};

// EMRPlayerCharacter.h (additions)
UCLASS()
class AEMRPlayerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    UFUNCTION(Server, Reliable)
    void Server_RequestOxygenMachineExit(AEMROxygenMachine* Machine);

    UFUNCTION(Server, Reliable)
    void Server_RequestOxygenMaskReturn(AEMROxygenMask* Mask);

    UFUNCTION(Client, Reliable)
    void Client_BeginOxygenMove(AEMROxygenMachine* Machine);

    UFUNCTION(Client, Reliable)
    void Client_EndOxygenMove(AEMROxygenMachine* Machine);

private:
    bool TryHandleOxygenMachineCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleOxygenMaskCancelInput(EAbilityInputID AbilityInputID);

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMROxygenMachine> ActiveOxygenMachine;
};
```

### Implementation Steps
1. Add `EMR.Machine.Oxygen` tag in `EMRTags` (declare/define) and ensure it is used by the oxygen machine interactable component.
2. Extend `UEMRDifficultyTuningData` with a difficulty scalar map + accessor for oxygen treatment completion delay.
3. Implement `AEMROxygenMask`:
   - Configure interactable (pick) and carryable (use tag = `EMR.Abilities.Treatment.Oxygen`, place tag = none).
   - Override `Pickup` to reject when machine is moving or mask is attached.
   - Track `MaskState` replication; on rep, update interactable enabled.
   - Provide `AttachToMachineHome`, `AttachToPatient`, and `ReturnToMachine` helpers.
4. Implement `AEMROxygenMachine`:
   - Create mesh + cable components; link cable end to mask mesh socket; update in Tick.
   - Track `CurrentMover`, `CurrentPatient`, `bTreatmentActive`; handle move follow, speed scaling, and auto cleanup if mover invalid.
   - Implement `TryStartMove`, `StopMove`, `ToggleMove` and cache/restore mover walk speed.
   - Keep machine interactable while moving so the current mover can toggle off with interact; ignore other players in `TryStartMove`.
   - Implement `TryAttachMaskToPatient` with tolerance check and treatment validation.
   - Start treatment timer using `GetOxygenTreatmentCompletionDelay` and call `CompleteTreatmentForPatient` on completion.
5. Add `UEMRGameplayAbility_OxygenMachine` (server-only) triggered by `EMR.Machine.Oxygen`:
   - Calls `ToggleMove` on the machine; ignores other players if already moving.
6. Add `UEMRGameplayAbility_UseOxygenTreatment` triggered by `EMR.Abilities.Treatment.Oxygen`:
   - Validate mask + target patient + tolerance; call machine to attach mask and start timer.
7. Update `AEMRPlayerCharacter`:
   - Add `ActiveOxygenMachine` pointer + client RPCs to set/unset when moving.
   - Add server RPC `Server_RequestOxygenMachineExit` (cancel move).
   - Add server RPC `Server_RequestOxygenMaskReturn` (cancel while carrying mask).
   - Add cancel handlers to route input to the oxygen machine/mask.
8. Update Content assets:
   - Oxygen machine BP: assign mask actor, sockets, cable settings, and interaction display name.
   - Oxygen mask item data: set `UseItemTag` to `EMR.Abilities.Treatment.Oxygen`, `ItemType` to `EMR.Items.Type.LifeSupport`.
   - Add/verify sockets: machine socket for cable start + mask socket for cable end + patient socket for mask attachment/tolerance.
   - Grant abilities to players (oxygen machine + oxygen treatment) in the GAS config/blueprints.

### WorldEvents
- `EMR.Machine.Oxygen` gameplay event: sent by `GA_Interact` when interacting with the oxygen machine; handled by `UEMRGameplayAbility_OxygenMachine` to start/stop move mode.
- `EMR.Event.Item.Pick` gameplay event: used by the oxygen mask to be picked up (standard item pick ability).
- `EMR.Abilities.Treatment.Oxygen` gameplay event: sent when using the carried mask on a patient; handled by `UEMRGameplayAbility_UseOxygenTreatment`.
- Treatment completion calls `UEMRTreatmentSubsystem::CompleteTreatmentForPatient(..., EMRTags::Abilities::Treatment::Oxygen, true)` on server.

### Critical Constraints
- All authoritative state changes (move start/stop, mask attach, treatment timer) occur on server (`HasAuthority()`).
- Mask cannot be detached by player input once attached; only automatic removal on timer completion.
- Machine is not interactable when the mask is carried or attached; movement is blocked while mask is in use.
- Player speed is reduced only while the machine is in move mode and restored on exit.
- Mask pickup is disabled while the machine is in move mode.

### Edge Cases
- Mask actor missing or not assigned on machine: machine interaction should early-out and log a warning.
- Patient mesh or mask socket missing: attachment fails gracefully; treatment does not start; mask stays in hand.
- Patient leaves or is destroyed mid-treatment: cancel treatment, return mask to machine, clear timer.
- Mover disconnects or becomes invalid: stop move mode, restore speed if possible.
- Difficulty tuning asset missing: treatment completes immediately (delay = 0.0f).
- Other players attempt to interact while someone is moving the machine: input is ignored (no state change).

### Acceptance Criteria
- Players can toggle move mode with interact; cancel also exits and restores speed.
- Mask is pickable only when machine is not moving and no one is carrying it.
- Mask attaches only to patient face socket within tolerance; invalid uses keep mask in hand.
- Machine cannot be moved or interacted with while mask is in use.
- Treatment completes after difficulty-scaled duration and auto-returns mask to machine.

---

## Assumptions
- [ ] Patient skeletal mesh has a socket for oxygen mask placement (e.g., `oxygen_mask_socket`).
- [ ] Oxygen mask mesh has a socket for cable end (e.g., `mask_cable_socket`).
- [ ] Oxygen machine mesh has a socket/anchor for cable start and mask home placement.
- [ ] Oxygen mask item data asset is available or will be created with `UseItemTag = EMR.Abilities.Treatment.Oxygen`.
- [ ] Treatment queue mapping includes oxygen treatment to `EMR.Patient.TreatmentQueue.WaitForOxygenTreatment`.

---

## Rejected Approaches

### Approach: Reuse `AEMRIntravenousMedicationStand` for oxygen machine
**Tried**: Considered extending IV stand to handle oxygen mask behavior.
**Failed because**: IV stand enforces bed binding, operator locking, and bag/cannula logic that conflict with oxygen mask carry + move mode.
**Lesson**: Oxygen machine should be a dedicated interactable actor with mask-specific state.

---

## Prototype Validation

### Round 1
**Tested**: Attaching a carryable actor to a generic `USceneComponent` anchor using `AttachToComponent` while locking carryable movement.
**Worked**: The attachment API is available on `AActor` and can target non-skeletal anchors (machine sockets).
**Failed**: Not executed in runtime; only compile-level validation.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Confirmed that mask can be attached to machine/home anchor without requiring `UEMRFixedPlacementComponent`.

### Round 2
**Tested**: Accessing `FGameplayEventData::TargetData` as `FGameplayAbilityTargetData_SingleTargetHit` for item use events.
**Worked**: Target data can be safely downcast to retrieve a `FHitResult` for tolerance checks.
**Failed**: Not executed in runtime; only compile-level validation.
**Wrong Assumptions**: None discovered.
**Spec Changes**: Plan uses `TargetData` hit location for mask placement tolerance.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, data structures, and implementation plan
- Documented assumptions, edge cases, and prototype validation

### v2
- Clarified player RPCs/cancel handling and move-mode interaction rules
- Added prototype validation round 2 details

---

## Blocker
