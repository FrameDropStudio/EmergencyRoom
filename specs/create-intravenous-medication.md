# Feature: Create Intravenous Medication

## Status: APPROVED

## Requirements

### Problem
Intravenous Medication needs a finalized, skill-based treatment interaction (not the prototype) that fits existing exam-style gameplay, adds consequences for failure, and delays patient discharge after success.

### What the Player Can Do
- Interact with an IV machine/stand assigned to a patient to begin the IV treatment.
- Get locked into a nearby interaction spot while performing the IV mini-interaction.
- Watch a decal move randomly over the patient’s arm within a small localized area.
- Press confirm to stop the decal and resolve the attempt.
- On success: see a success cue and start a treatment delay timer.
- On failure: see a failure cue, the patient loses patience based on Night Shift difficulty, and the decal resumes so the player can try again.
- Cancel/exit the IV interaction at any time, leaving the patient’s treatment state unchanged, and return later to continue.
- If the patient leaves mid-operation, the operator is forced out of the IV interaction.
- If the operator disconnects, the IV stand returns to its pre-interaction state (as if the player canceled).

### Acceptance Criteria
- IV treatment is initiated by interacting with an IV stand/machine (not by direct patient interaction).
- Only one operator can use an IV stand at a time; other players cannot start the same IV interaction.
- The player is locked to a defined interaction spot during the IV attempt, and released when they cancel, finish, disconnect, or the patient leaves.
- The moving decal is visible to the operator and nearby players, and stays within a bounded local area on the patient’s arm.
- Confirm input stops the decal and evaluates success using a tolerance around the patient socket `iv_socket`.
- On success, a success gameplay cue plays (visible to nearby players).
- On failure, a failure gameplay cue plays (visible to nearby players), the patient loses patience (scaled by Night Shift difficulty), and the player can retry indefinitely unless the patient leaves.
- After success, the patient does not complete treatment immediately; a delay timer starts (longer on harder difficulties).
- When the delay timer finishes, the patient completes treatment, pays, and leaves using the existing flow.
- Difficulty does NOT affect decal movement speed or bounds.

### Out of Scope
- New treatment types beyond Intravenous Medication.
- Changes to other exam/treatment mechanics unrelated to IV flow.
- New UI systems outside existing interaction cues and input flow.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UseIntravenousMedication.h` - current IV ability interface (prototype).
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseIntravenousMedication.cpp` - prototype IV completion flow to replace.
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` - machine interaction pattern (assigned patient, occupied state).
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - operator lock points and target tolerance pattern.
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` - decal usage and target validation patterns.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - exam-style minigame flow, cues, and target socket handling.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - confirm input and exam input mapping hooks.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - treatment queue and completion API.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - payout/exit logic after treatment completion.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - treatment eligibility and patience handling.
- `Source/LOD/Public/GAS/Attributes/EMRPatientAttributeSet.h` - Patience attribute.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - difficulty scalars used across systems.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - runtime difficulty access.

### Existing Patterns
- Exam machines lock the operator and swap input mapping contexts via `AEMRPlayerCharacter::Client_Begin*Exam`.
- Target-socket tolerance checks exist in XRay/Ultrasound flows and can be mirrored for IV success checks.
- Treatment completion and patient leave/pay flow is centralized in `UEMRTreatmentSubsystem::CompleteTreatmentForPatient`.

### Terminology
- Treatment tag: `EMR.Abilities.Treatment.IntravenousMedication`
- Treatment queue tag: `EMR.Patient.TreatmentQueue.WaitForIntravenousMedication`
- Shared patient socket: `iv_socket`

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
- IV stand has no assigned bed or the bed has no patient → interaction disabled.
- Patient lacks `iv_socket` on resolved mesh → interaction disabled and log warning.
- Patient no longer needs IV treatment (queue tag removed) → stand disables and clears state.
- Patient enters `EMR.Patient.Phase.Leaving` or is destroyed → force operator exit and stop.
- Operator disconnects → treat as cancel, preserve decal offset for later resume.
- Completion timer fires after patient already left → ignore and clear pending state.
- Cue tags not set → skip cue execution without blocking gameplay.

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
- [ ] Applying patience penalty via `ApplyModToAttribute` is acceptable for this project’s GAS conventions.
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
**Tested**: Stubbed code paths for `ApplyModToAttribute` on patient ASC and socket-based decal positioning.
**Worked**: API usage aligns with existing GAS includes and socket transform patterns.
**Failed**: No runtime compilation performed in this phase.
**Wrong Assumptions**: None identified yet.
**Spec Changes**: Added explicit reliance on patient mesh socket resolution + `ApplyModToAttribute` for patience penalty.

### Round 2
**Tested**: Accessing `AEMRNightShiftGameState::GetDifficultyTuning()` + `GetCurrentNightShiftDefinition()` to derive difficulty tier.
**Worked**: Public accessors exist in `EMRNightShiftGameState` for difficulty tuning + current definition.
**Failed**: No runtime compilation performed in this phase.
**Wrong Assumptions**: None identified yet.
**Spec Changes**: Added explicit assumption about difficulty tier availability.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs for IV stand actor, machine ability, player input routing, and difficulty tuning scalars.
- Documented gameplay cue tags, replication plan, and delayed completion flow.

### v2
- Clarified decal net update interval, pause/hide behavior on cancel, and operator disconnect handling.
- Added Round 2 prototype validation notes.

---

## Blocker
