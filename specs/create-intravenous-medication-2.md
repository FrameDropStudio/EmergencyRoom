# Feature: Create Intravenous Medication 2

## Status: APPROVED

## Requirements

### Problem
Players need a multiplayer-friendly Intravenous Medication treatment interaction that feels like other exam machines, with clear success/fail feedback, patience consequences, and a delayed completion flow.

### What the Player Can Do
- Interact with an IV stand to begin the treatment on a patient.
- Get locked into a nearby operator spot while the treatment is active.
- Watch a decal move randomly over the patient's arm area and press confirm to stop it.
- Succeed if the decal stops within a tolerance around the patient's IV socket, triggering a success gameplay cue.
- Fail if it stops outside the tolerance, triggering a failure cue and reducing the patient's patience based on nightshift difficulty; the decal then resumes and the player can try again.
- Cancel/exit the IV treatment at any time; the patient remains in the same state and the player can return later to continue.
- See other players' IV decals and cues when nearby.
- Be prevented from operating the same IV stand if another player is already using it.
- Be forced out of the IV treatment if the patient leaves mid-operation.

### Acceptance Criteria
- Interacting with the IV stand starts the IV treatment loop and locks the operator in place.
- The IV decal moves continuously within a local area around the patient's arm and is visible to nearby players.
- Confirm input stops the decal; success/failure is determined by proximity to the `iv_socket`.
- On success, a success cue plays and a completion timer starts (duration scales with nightshift difficulty); only when the timer finishes does the normal treatment-complete flow run (payment and patient leaving).
- On failure, a failure cue plays, patient patience decreases based on nightshift difficulty, and the decal resumes; retries are unlimited.
- Cancelling or disconnecting ends the operator's interaction but does not change the patient's treatment state; returning resumes the treatment.
- Only one operator can run the IV stand at a time.
- If the patient leaves while the IV treatment is active, the operator exits the interaction.

### Out of Scope
- Final balancing of movement bounds, speed, and difficulty scalars.
- New UI screens beyond existing interaction prompts.
- Additional IV treatment types beyond Intravenous Medication.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Exam-style machine with operator lock, replicated movement, and cue logic.
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` - Exam machine with operator lock/exit and success/fail flow.
- `Source/LOD/Public/Interaction/EMRInteractableComponent.h` - Interaction event tags and gating for interactables.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CTScanMachine.cpp` - Pattern for machine ability trigger and OptionalObject usage.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseIntravenousMedication.cpp` - Existing prototype IV treatment ability.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - Treatment completion and patient treatment queue access.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Difficulty-based tuning data.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Difficulty access at runtime.
- `Source/LOD/Public/GAS/EMRTags.h` - Tags for treatments and machine events.

### Existing Patterns
- Exam machines lock the operator at an arrow component, manage per-machine interaction state, and use GameplayEvents/Ability triggers for interaction.
- Success/failure results are conveyed via gameplay cues.
- Treatment completion is handled through the treatment subsystem once the required exam/treatment is satisfied.

### Terminology
- "Treatment" refers to a patient-required action tracked in the treatment subsystem.
- "Nightshift difficulty" controls tuning for patient patience and timing.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h` - add machine tag for IV stand.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define machine tag for IV stand.
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - new IV stand actor (interaction + decal + operator lock).
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - IV stand logic, replication, and treatment flow.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_IntravenousMedicationStand.h` - new ability to start/stop IV stand.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_IntravenousMedicationStand.cpp` - ability implementation.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add IV stand client/server hooks and active state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - handle confirm/cancel routing for IV stand.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - add IV delay + patience penalty scalars.
- `Source/LOD/Private/Data/EMRDifficultyTuningData.cpp` - no logic change expected (asset ID only), verify includes.
- `Config/DefaultGameplayTags.ini` - add new GameplayCue tags for IV success/failure.
- `Content/` (data/assets) - update DifficultyTuning asset values; set IV stand cue tags + input mapping in BP.

### Data Structures
```cpp
UCLASS()
class LOD_API AEMRIntravenousMedicationStand : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMRIntravenousMedicationStand();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void TryStartTreatment(AEMRPlayerCharacter* Player);
    void StopTreatment(AEMRPlayerCharacter* Player, bool bFromCancel);
    void HandleConfirmPressed(AEMRPlayerCharacter* Player);

    UFUNCTION(BlueprintPure, Category = "EMR|IV|State")
    AEMRPlayerCharacter* GetCurrentOperator() const { return CurrentOperator; }

    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

protected:
    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UStaticMeshComponent> StandMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UDecalComponent> NeedleDecal = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UArrowComponent> OperatorLockPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UArrowComponent> OperatorExitPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UEMRInteractableComponent> InteractableComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Input")
    TObjectPtr<UInputMappingContext> TreatmentInputMappingContext = nullptr;

    UPROPERTY(EditInstanceOnly, Category = "EMR|IV|Patient")
    TObjectPtr<AEMRTreatmentBed> AssignedBed = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Patient")
    FName PatientMeshComponentName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Patient")
    FName PatientMeshComponentTag = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Patient")
    FName TargetSocketName = TEXT("iv_socket");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Decal")
    FVector DecalBounds = FVector(15.0f, 15.0f, 0.0f);

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Decal", meta = (ClampMin = "0.0"))
    float DecalMoveSpeed = 15.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Decal", meta = (ClampMin = "0.0"))
    float TargetToleranceRadius = 8.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag SuccessCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag FailureCueTag;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentPatient)
    TObjectPtr<AEMRPatient> CurrentPatient = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentOperator)
    TObjectPtr<AEMRPlayerCharacter> CurrentOperator = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_DecalOffset)
    FVector DecalOffset = FVector::ZeroVector;

    UPROPERTY(ReplicatedUsing = OnRep_DecalActive)
    bool bDecalActive = false;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Decal", meta = (ClampMin = "0.01"))
    float DecalNetUpdateInterval = 0.1f;

    UPROPERTY(Transient)
    FVector DecalTargetOffset = FVector::ZeroVector;

    UPROPERTY(Replicated)
    bool bCompletionPending = false;

    UPROPERTY()
    FTimerHandle CompletionTimer;

    UFUNCTION()
    void OnRep_CurrentPatient();

    UFUNCTION()
    void OnRep_CurrentOperator();

    UFUNCTION()
    void OnRep_DecalOffset();

    UFUNCTION()
    void OnRep_DecalActive();
};
```

```cpp
UCLASS()
class LOD_API UEMRGameplayAbility_IntravenousMedicationStand : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_IntravenousMedicationStand();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
};
```

```cpp
UFUNCTION(Server, Reliable)
void Server_RequestIVStandExit(AEMRIntravenousMedicationStand* Stand);

UFUNCTION(Server, Reliable)
void Server_HandleIVStandConfirm(AEMRIntravenousMedicationStand* Stand);

UFUNCTION(Client, Reliable)
void Client_BeginIVTreatment(AEMRIntravenousMedicationStand* Stand, UInputMappingContext* ExamIMC);

UFUNCTION(Client, Reliable)
void Client_EndIVTreatment(AEMRIntravenousMedicationStand* Stand);
```

```cpp
UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
float GetIntravenousMedicationFailurePatiencePenalty(const EEMRNightShiftDifficultyTier Difficulty) const
{
    return IntravenousMedicationFailurePatiencePenalty.GetValue(Difficulty, 0.0f);
}

UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
float GetIntravenousMedicationCompletionDelay(const EEMRNightShiftDifficultyTier Difficulty) const
{
    return IntravenousMedicationCompletionDelaySeconds.GetValue(Difficulty, 0.0f);
}

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
FEMRDifficultyScalarMap IntravenousMedicationFailurePatiencePenalty;

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
FEMRDifficultyScalarMap IntravenousMedicationCompletionDelaySeconds;
```

### Implementation Steps
1. Add `EMR.Machine.IntravenousMedication` tag to `EMRTags` (declare/define) so `GA_Interact` routes IV stand interactions.
2. Add new gameplay cue tags in `Config/DefaultGameplayTags.ini` for IV success/failure.
3. Create `AEMRIntravenousMedicationStand` with replicated operator/patient state, decal component, and lock points.
4. Implement stand state flow:
   - Resolve `CurrentPatient` from `AssignedBed->GetCurrentPatient()` on server, replicate to clients.
   - Resolve patient mesh via tag/name (fallback to `GetMesh()`), disable interaction if missing or `iv_socket` not found.
   - Disable interaction when no valid patient, when patient does not need IV treatment, or when completion delay is active.
   - On `TryStartTreatment`: lock operator (movement disable + snap to lock point), set `bDecalActive=true`, start decal movement.
   - On cancel/exit or disconnect: unlock operator, clear `CurrentOperator`, hide decal but preserve offsets for resume.
   - On patient leaving: force stop operator and clear current patient.
5. Implement random decal movement on server (tick):
   - Maintain `DecalOffset` and `DecalTargetOffset` in patient mesh space around `iv_socket`.
   - Move toward target at `DecalMoveSpeed`; when reached, pick a new random target within `DecalBounds`.
   - Replicate `DecalOffset` at `DecalNetUpdateInterval` (e.g., 10 Hz) and apply in `OnRep_DecalOffset` to drive decal transform on all clients.
6. Implement confirm handling:
   - `Server_HandleIVStandConfirm` calls `Stand->HandleConfirmPressed`.
   - If within `TargetToleranceRadius` of `iv_socket`, success:
     - Execute success cue on patient ASC.
     - Stop decal, release operator, disable interaction, start delayed completion timer.
   - If outside tolerance, failure:
     - Execute failure cue on patient ASC.
     - Apply patience penalty scaled by nightshift difficulty (from `AEMRNightShiftGameState` + DifficultyTuning).
     - Resume decal movement (no limit on attempts).
7. Implement delayed completion:
   - Use difficulty tuning scalar for IV delay (longer for harder tiers) from `AEMRNightShiftGameState` + DifficultyTuning.
   - On timer completion, call `UEMRTreatmentSubsystem::CompleteTreatmentForPatient(Patient, EMRTags::Abilities::Treatment::IntravenousMedication, true)` if still valid and pending.
8. Add `UEMRGameplayAbility_IntravenousMedicationStand` patterned after CTScan/XRay machine abilities and grant as passive to player.
9. Update `AEMRPlayerCharacter`:
   - Add `ActiveIVStand` + `ActiveIVInputMappingContext`.
   - Implement `Client_BeginIVTreatment`/`Client_EndIVTreatment` to swap input mapping context.
   - Route `Confirm` to `TryHandleIVStandConfirm` when active.
   - Route `Cancel` to `TryHandleIVStandCancel` when active.
10. Update the DifficultyTuning data asset to include IV failure penalty + completion delay values (random defaults for now).
11. Assign IV stand blueprint assets:
   - Set `AssignedBed`, `TreatmentInputMappingContext`, cue tags, decal material/size, and lock/exit points in editor.

### WorldEvents
- Interaction sends `FGameplayEventData` with `EventTag = EMRTags::Machine::IntravenousMedication`, `Target = CurrentPatient`, `OptionalObject = this`.
- Success/failure executes gameplay cues on the patient ASC:
  - `ASC->ExecuteGameplayCue(SuccessCueTag, CueParams)`
  - `ASC->ExecuteGameplayCue(FailureCueTag, CueParams)`
- Failure reduces patience via ASC attribute modification:
  - `ASC->ApplyModToAttribute(UEMRPatientAttributeSet::GetPatienceAttribute(), EGameplayModOp::Additive, -Penalty)`
- Completion timer fires and calls:
  - `UEMRTreatmentSubsystem::CompleteTreatmentForPatient(Patient, EMRTags::Abilities::Treatment::IntravenousMedication, true)`

### Critical Constraints
- All authoritative state changes (operator lock, decal movement, patience changes, treatment completion) occur on the server.
- Decal movement bounds/speed are fixed and not scaled by difficulty.
- Must use socket `iv_socket` for tolerance checks.
- Only one operator at a time; additional interactions are rejected while occupied.
- Cancels/disconnects must leave patient treatment state untouched and keep IV stand progress.
- Treatment completion is delayed via timer; no immediate patient payout/exit.

### Edge Cases
- IV stand has no assigned bed or the bed has no patient -> interaction disabled.
- Patient lacks `iv_socket` on resolved mesh -> interaction disabled and log warning.
- Patient no longer needs IV treatment (queue tag removed) -> stand disables and clears state.
- Patient enters `EMR.Patient.Phase.Leaving` or is destroyed -> force operator exit and stop.
- Operator disconnects -> treat as cancel, preserve decal offset for later resume.
- Completion timer fires after patient already left -> ignore and clear pending state.
- Cue tags not set -> skip cue execution without blocking gameplay.

### Acceptance Criteria
- IV stand interaction uses machine tag routing and only allows one operator.
- Operator lock/unlock works for confirm, cancel, disconnect, and patient leaving.
- Decal movement is replicated and visible to nearby players.
- Confirm resolves success/failure using `iv_socket` tolerance and cues.
- Failure reduces patience using difficulty-based penalty and allows retries.
- Success starts difficulty-scaled delay and completes treatment after timer.

---

## Assumptions
- [ ] `iv_socket` exists on the patient mesh resolved by the IV stand.
- [ ] The IV stand can be assigned to a treatment bed per instance in current maps.
- [ ] A suitable input mapping context exists (or will be created) for IV confirm/cancel.
- [x] `ApplyModToAttribute` is available on `UAbilitySystemComponent` for patience reduction.
- [x] Patient mesh resolution via tag/name + socket lookup APIs is available in UE 5.7.
- [ ] A DifficultyTuning asset is available and can be updated with IV-specific scalars.
- [ ] Night Shift difficulty tier is always available at runtime via `AEMRNightShiftGameState`.

---

## Rejected Approaches

### Approach: Reuse `UEMRGameplayAbility_UseIntravenousMedication` without a stand
**Tried**: Keep interaction on patient like the prototype ability.
**Failed because**: Requirements mandate a stand interaction, operator lock, shared decal visibility, and stand state persistence.
**Lesson**: IV needs a dedicated world actor similar to exam machines, not a pure patient interaction.

### Approach: Subclass `AEMRBaseMachine`
**Tried**: Use exam machine base for IV stand.
**Failed because**: Base class auto-wires to exam queue flow and selects nearest patient, which conflicts with treatment-bed assignment.
**Lesson**: IV stand should be a dedicated interactable actor with explicit bed binding.

---

## Prototype Validation

### Round 1
**Tested**: Prototype calls to `UAbilitySystemComponent::ApplyModToAttribute` for patience reduction and access to difficulty tuning + night shift definition for difficulty tier.
**Worked**: UE 5.7 GAS exposes `ApplyModToAttribute`; `AEMRNightShiftGameState` accessors are public.
**Failed**: No runtime compilation performed in this phase.
**Wrong Assumptions**: None identified yet.
**Spec Changes**: Marked `ApplyModToAttribute` availability as validated.

### Round 2
**Tested**: Resolving patient mesh via tag/name and checking `iv_socket` with `DoesSocketExist` + `GetSocketTransform`.
**Worked**: API usage matches UE 5.7 component lookup + socket transform signatures.
**Failed**: No runtime compilation performed in this phase.
**Wrong Assumptions**: None identified yet.
**Spec Changes**: Added explicit mesh-resolution step and assumption validation.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs for IV stand actor, machine ability, player input routing, and difficulty tuning scalars.
- Documented gameplay cue tags, replication plan, and delayed completion flow.
- Added Round 1 prototype validation notes.

### v2
- Clarified patient mesh resolution step and documented socket lookup validation.
- Added Round 2 prototype validation notes.

---

## Blocker
