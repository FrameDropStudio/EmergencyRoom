# Feature: XRay machine exam

## Status: APPROVED

## Requirements

### Problem
Players need a hands‑on X‑ray exam that links to the patient’s pathology, provides clear completion feedback, and returns the patient to their existing care flow without breaking patience behavior.

### What the Player Can Do
- Interact with the X‑ray machine to start the exam and be locked in front of it with dedicated exam controls.
- Move the X‑ray head left/right and up/down within the allowed range to position it over the patient.
- Automatically validate targets by aligning the X‑ray head within a tolerance radius of each required pathology socket.
- Trigger a gameplay cue each time a correct socket is found.
- Complete the exam only after all required sockets for that patient have been found and their gameplay cues have finished.
- Cancel at any time to exit the exam and regain normal control (X‑ray head stays where it is).
- After completion, see the patient leave the X‑ray table and continue their exam/treatment flow.
- If the player leaves mid‑exam, the patient stays on the table in the same exam state unless their patience reaches 0, in which case they leave via the existing patient leaving flow.
- Only one player can use a given X‑ray machine at a time.

### Acceptance Criteria
- Interacting with the machine starts an X‑ray exam state and locks the player in front of the machine with exam input actions active.
- The X‑ray head moves on two axes and respects designer‑tunable movement speed and clamp ranges.
- The required targets are the union of all sockets for the patient’s pathologies.
- Each time a new target is found, a gameplay cue plays; repeated overlap of already‑found sockets is ignored.
- The exam completes only after all required targets have been found and their cues have ended.
- Cancelling exits the exam immediately, restores normal controls, and keeps the X‑ray head at its last position; the patient remains on the table (unless patience hits 0).
- If the patient’s patience reaches 0 while on the X‑ray table, they leave via the existing out‑of‑patience flow.

### Out of Scope
- Creating new animation or gameplay cue assets in the editor.
- Authoring patient skeletal mesh sockets (assumed provided by you).
- New UI screens outside the existing interaction flow.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` - Base exam machine class (machine type tag, patient assignment, interaction event data).
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Interaction payload + exam queue integration.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Machine that locks player in place (seat/exit points).
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Pattern for locking/unlocking player and cancel-to-exit behavior.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_Interact.h` - Interaction ability entry point.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Sends gameplay event built by interactable.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PerformXRay.h` - Existing X‑ray ability definition.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` - Exam completion via ExamQueueSubsystem.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - Exam queue ownership and completion.
- `Source/LOD/Public/Data/EMRExamRequirementsForPathologyMapping.h` - Pathology → required exams mapping.
- `Source/LOD/Public/Characters/Patient/EMRPatientData.h` - Patient data asset with pathology tags.
- `Source/LOD/Public/Data/EMRCTScanTargetData.h` - Existing pathology‑target mapping pattern.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Input mapping context handling.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Cancel input handling for seated machines.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Patience drain and out‑of‑patience handling.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Patient out‑of‑patience flow entry point.

### Existing Patterns
- Machines use `AEMRBaseMachine` to emit interaction events and to subscribe to exam queue events.
- Interaction is driven by `UEMRGameplayAbility_Interact` sending gameplay events.
- Player lock/cancel patterns exist in reception seat logic.
- Exam completion uses `UEMRExamQueueSubsystem::CompleteExamForPatient`.
- Pathology‑specific targeting data exists for CT scan via a data table.

### Terminology
- Exam tag: `EMR.Abilities.Exam.XRay`
- Machine tag: `EMR.Machine.XRay`
- Queue tag: `EMR.Patient.ExamQueue.WaitingForXRay`
- Navigation intent tag: `EMR.GMS.AI.Navigation.MoveToXRay`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRXRayTargetData.h` (new) - Pathology → XRay socket mapping row.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` (modify) - Add XRay targets data table reference + getter.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` (new) - XRay machine actor.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` (new) - XRay machine behavior (movement, validation, cues).
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_XRayMachine.h` (new) - Gameplay ability to start/stop XRay exam.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` (new) - Ability implementation.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` (modify) - XRay input actions, RPCs, active machine state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` (modify) - Bind XRay inputs + cancel handling.
- Content assets (editor): XRay targets DataTable, XRay machine BP, input mapping context + actions, patient montage, patient sockets.

### Data Structures

```cpp
// Source/LOD/Public/Data/EMRXRayTargetData.h
USTRUCT(BlueprintType)
struct LOD_API FEMRXRayTargetData : public FTableRowBase
{
    GENERATED_BODY()

    /** Pathology that requires these XRay socket targets. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|XRay", meta = (Categories = "EMR.Patient.Pathology"))
    FGameplayTag PathologyTag;

    /** Socket names on the patient skeletal mesh to target. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|XRay")
    TArray<FName> SocketNames;
};
```

```cpp
// Source/LOD/Public/Interaction/EMRXRayMachine.h
UCLASS()
class LOD_API AEMRXRayMachine : public AEMRBaseMachine
{
    GENERATED_BODY()

public:
    AEMRXRayMachine();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void TryStartExam(class AEMRPlayerCharacter* Player);
    void StopExam(class AEMRPlayerCharacter* Player, bool bFromCancel);
    void SetMoveInput(class AEMRPlayerCharacter* Player, float InputX, float InputY);

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<USceneComponent> XAxisMover = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<USceneComponent> YAxisMover = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UStaticMeshComponent> XRayHeadMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UArrowComponent> OperatorLockPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UArrowComponent> OperatorExitPoint = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Input")
    TObjectPtr<UInputMappingContext> ExamInputMappingContext = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement", meta = (ClampMin = "0.0"))
    float XMoveSpeed = 80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement", meta = (ClampMin = "0.0"))
    float YMoveSpeed = 80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement")
    float XMinOffset = -50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement")
    float XMaxOffset = 50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement")
    float YMinOffset = -50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement")
    float YMaxOffset = 50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Targets", meta = (ClampMin = "0.0"))
    float TargetSocketToleranceRadius = 20.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Targets", meta = (ClampMin = "0.0"))
    float PatientAttachDistance = 80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Patient")
    TObjectPtr<USceneComponent> PatientAttachComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Patient")
    FName PatientAttachSocketName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Patient")
    TObjectPtr<UAnimMontage> PatientEnterTableMontage = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag TargetFoundCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Cue", meta = (ClampMin = "0.0"))
    float TargetFoundCueDuration = 0.75f;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentOperator, VisibleAnywhere, Category = "EMR|XRay|State")
    TObjectPtr<class AEMRPlayerCharacter> CurrentOperator = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_XAxisOffset, VisibleAnywhere, Category = "EMR|XRay|State")
    float XAxisOffset = 0.0f;

    UPROPERTY(ReplicatedUsing = OnRep_YAxisOffset, VisibleAnywhere, Category = "EMR|XRay|State")
    float YAxisOffset = 0.0f;

    UFUNCTION()
    void OnRep_CurrentOperator();

    UFUNCTION()
    void OnRep_XAxisOffset();

    UFUNCTION()
    void OnRep_YAxisOffset();

private:
    void UpdateHeadOffsets(float DeltaSeconds);
    void TryAttachPatient();
    void DetachPatient(class AEMRPatient* Patient);
    void RefreshRequiredSockets();
    void ValidateTargetSockets();
    void HandleTargetFound(const FName& SocketName, const FVector& SocketLocation);
    void HandleCueFinished();
    void ResetExamState();

    UPROPERTY(Transient)
    TWeakObjectPtr<class AEMRPatient> CachedAssignedPatient;

    UPROPERTY(Transient)
    TArray<FName> RequiredSocketNames;

    UPROPERTY(Transient)
    TSet<FName> FoundSocketNames;

    UPROPERTY(Transient)
    FVector2D MoveInputAxis = FVector2D::ZeroVector;

    UPROPERTY(Transient)
    int32 PendingCueCount = 0;

    UPROPERTY(Transient)
    bool bPatientOnTable = false;
};
```

```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_XRayMachine.h
UCLASS()
class LOD_API UEMRGameplayAbility_XRayMachine : public UEMRGameplayAbility
{
    GENERATED_BODY()
public:
    UEMRGameplayAbility_XRayMachine();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h (additions)
UFUNCTION(Server, Reliable)
void Server_SetXRayMoveInput(class AEMRXRayMachine* Machine, float InputX, float InputY);

UFUNCTION(Server, Reliable)
void Server_RequestXRayExit(class AEMRXRayMachine* Machine);

UFUNCTION(Client, Reliable)
void Client_BeginXRayExam(class AEMRXRayMachine* Machine, UInputMappingContext* ExamIMC);

UFUNCTION(Client, Reliable)
void Client_EndXRayExam(class AEMRXRayMachine* Machine);

UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
TObjectPtr<UInputAction> XRayMoveLeftInputAction = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
TObjectPtr<UInputAction> XRayMoveRightInputAction = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
TObjectPtr<UInputAction> XRayMoveForwardInputAction = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
TObjectPtr<UInputAction> XRayMoveBackwardInputAction = nullptr;
```

### Implementation Steps
1. Add `FEMRXRayTargetData` struct and include in a new DataTable asset for XRay socket targets.
2. Extend `UEMRSubsystemConfig` with a new `UDataTable*` reference + getter for XRay target data.
3. Implement `AEMRXRayMachine`:
   - Build component hierarchy: MachineMesh (root) → XAxisMover → YAxisMover → XRayHeadMesh.
   - Add operator lock/exit arrows and patient attach component/socket fields.
   - Track `CurrentOperator`, `XAxisOffset`, `YAxisOffset`, required sockets, found sockets, and pending cue count.
   - On server tick while exam active: apply input → move head → validate sockets.
   - When a new socket is found, trigger the cue and mark found; ignore already-found sockets.
     - Increment `PendingCueCount` and start a timer for `TargetFoundCueDuration` to call `HandleCueFinished` (decrement + remove cue).
   - When all sockets are found and pending cues are 0, complete exam.
   - `StopExam(..., bFromCancel=true)` must preserve head offsets and found socket progress.
   - Clearing the operator (cancel/disconnect) must keep patient attached and retain progress for the next operator.
4. Implement `UEMRGameplayAbility_XRayMachine` (ServerOnly):
   - Triggered by `EMR.Machine.XRay`.
   - Validate machine, patient assigned, and no current operator.
   - Call `Machine->TryStartExam(Player)`.
5. Update `AEMRPlayerCharacter`:
   - Add `UInputAction*` fields for IA_XRay_MoveLeft/Right/Forward/Backward.
   - Bind actions in `SetupPlayerInputComponent` to set axis intent (Started/Completed).
   - Maintain local axis state and call `Server_SetXRayMoveInput`.
   - Extend cancel flow: if XRay active, call `Server_RequestXRayExit` and stop processing.
6. On exam completion, `AEMRXRayMachine` sends a GameplayEvent with `EMR.Abilities.Exam.XRay` to the operator’s `AEMRPlayerController` (payload includes patient + machine). This triggers `UEMRGameplayAbility_PerformXRay` to complete the exam via `UEMRExamQueueSubsystem`.
7. Ensure patient attach/detach:
   - When assigned patient is close to wait point, attach to `PatientAttachComponent` socket and play montage.
   - On patient clear (exam complete or out-of-patience), detach and re‑enable movement.
8. Content setup (editor): update SubsystemConfig asset to reference XRay target DataTable; set machine BP properties, input mapping context, and patient animation montage.

### WorldEvents
- `EMR.Machine.XRay` gameplay event from Interact → starts exam (GA_XRayMachine).
- `EMR.Abilities.Exam.XRay` gameplay event from XRay machine when all sockets found → completes exam (GA_PerformXRay).
  - Payload: `EventTag = EMR.Abilities.Exam.XRay`, `Target = Patient`, `OptionalObject = Machine`, `EventMagnitude = 1.0f`.
- Navigation intent from `UEMRExamQueueSubsystem` + `UEMRNavigationIntentSubsystem` uses `EMR.GMS.AI.Navigation.MoveToXRay` to move patient to machine.

### Critical Constraints
- All authoritative state changes (operator, movement, patient attach, exam completion) happen on server.
- Only one operator per XRay machine at a time.
- Cancelling does not reset machine offsets or found socket state.
- UI/input mapping changes are client-only on the owning player.
- Editor-exposed properties must use `EMR` parent category.

### Edge Cases
- No assigned patient or no XRay target sockets → exam start is rejected with a warning log.
- Socket names missing on patient mesh → skip missing sockets; if none remain, reject exam start.
- Patient leaves (patience 0) while on table → GameMode clears occupancy; machine detaches patient and resets state.
- Multiple pathologies → union sockets with de-duplication.
- Operator disconnects or gets destroyed → machine clears operator and stops exam input.

### Acceptance Criteria
- Interacting with XRay machine starts exam and locks player in front of it with custom IMC.
- XRay head moves in X/Y with designer-tunable speed and clamps.
- Required sockets are union of patient pathologies; duplicate hits are ignored.
- Cue plays for each newly found socket; exam completes after all sockets found + cues finished.
- Cancel exits exam and leaves patient on table; head stays at last position.
- Patient leaving due to 0 patience clears machine and resumes existing leaving flow.

---

## Assumptions
- [ ] SubsystemConfig asset can be extended to reference a new XRay targets DataTable without breaking loading.
- [ ] Patient skeletal mesh sockets for all relevant pathologies are authored and named to match DataTable entries.
- [ ] `UAbilitySystemComponent::ExecuteGameplayCue` + `RemoveGameplayCue` is acceptable for cue playback timing.
- [ ] PlayerCharacter blueprints will be updated to assign the four new XRay input actions.
- [ ] A gameplay cue tag for XRay target success is defined in the project gameplay tags list.

---

## Rejected Approaches

### Approach: Client RPC directly on machine for move input
**Tried**: Plan to call `Server_SetMoveInput` on `AEMRXRayMachine` from client.
**Failed because**: The machine is not owned by the client, so server RPC would be rejected.
**Lesson**: Route input through the owning `AEMRPlayerCharacter` server RPC instead.

---

## Prototype Validation

### Round 1
**Tested**: Wrote a temporary C++ prototype to verify API usage for patient socket lookup (`GetMesh()->DoesSocketExist`), gameplay cue execution/removal on ASC, and Enhanced Input mapping context add/remove on a local player.
**Worked**: All referenced APIs are present in the codebase headers and usable from module `LOD`.
**Failed**: No runtime execution performed in this environment (compile/run not attempted).
**Wrong Assumptions**: None discovered.
**Spec Changes**: None.

### Round 2
**Tested**: Temporary prototype for dispatching `FGameplayEventData` through `AEMRPlayerController::SendGameplayEvent`.
**Worked**: Event payload wiring (EventTag/Target/OptionalObject/EventMagnitude) is compatible with existing interface.
**Failed**: No runtime execution performed in this environment (compile/run not attempted).
**Wrong Assumptions**: None discovered.
**Spec Changes**: Added explicit event payload details in WorldEvents.

---

## Changelog

### v1
- Added initial Technical Specs, data structures, and implementation plan.

### v2
- Expanded machine/player data structures, cue timing flow, and event payload details.

---

## Blocker
