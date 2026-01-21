# Feature: CTScan exam

## Status: APPROVED

## Requirements

### Problem
Players need a clear, skill-based CT scan exam that feels like operating a real machine: start the scan, time the stop, and confirm the correct body location for a pathology.

### What the Player Can Do
- Place or use a CT scan machine with an assigned patient lying on its table, similar to the X-Ray and Ultrasound exams.
- Press a **Start** mesh button to begin the table sliding back and forth along the X axis under a fixed laser zone.
- Watch the laser zone appear on the patient’s body as the patient moves with the table.
- Press a **Validate** mesh button to stop the table when the laser zone is over the correct pathology socket.
- On correct alignment, see a CT scan success gameplay cue and complete the CT scan exam for that patient.
- On incorrect alignment, see a CT scan failure gameplay cue, the table returns smoothly to its start position with the laser off, and the player can start again with Start.
- Cancel/exit the exam without changing the patient state or the table state; the scan continues as it was.

### Acceptance Criteria
- The CT scan machine exposes two in-world mesh buttons: **Start** and **Validate**.
- When Start is pressed with a patient assigned, the table moves back and forth along the X axis.
- The laser zone remains fixed in machine space; the patient moves through it on the table.
- The laser is visible to all players.
- Validate stops the table and evaluates whether the laser zone overlaps the correct pathology socket.
- Correct alignment triggers a CT scan success gameplay cue and marks the CT scan exam complete for that patient.
- Incorrect alignment triggers a CT scan failure gameplay cue; the table returns smoothly to its start position, the laser turns off, and the player must press Start again to retry.
- Each CT scan pathology has exactly one valid socket.
- If the patient’s patience reaches 0 at any time, the patient leaves the exam as per existing patient flow.
- Cancel input exits the player from the exam without altering patient state, table state, or laser state.

### Out of Scope
- New UI panels/HUD screens for CT scan.
- New patient pathology data or socket authoring.
- New patient animations beyond existing table/bed behavior.
- Timers, scoring systems, or additional rewards/penalties beyond success/failure cues.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` – base exam machine lifecycle, patient assignment/release hooks.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` – queue integration and exam completion handling.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` – machine components, patient attachment, target socket validation, operator flow.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` – moving axes, socket proximity checks, gameplay cues, exam completion.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` – exam flow, operator locking, mesh component selection patterns.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` – target socket selection from data table; completion and retry flow.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` – line-trace mesh selection logic used for ultrasound sliders; exam input routing.
- `Source/LOD/Public/Data/EMRXRayTargetData.h` – pathology → patient socket names pattern.
- `Source/LOD/Public/Data/EMRUltrasoundTargetData.h` – similar pathology → socket target mapping.
- `Source/LOD/Public/Data/EMRCTScanTargetData.h` – CT scan target data exists (normalized 0–1 points).
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` – data table wiring for exam mappings and target tables (XRay/Ultrasound).
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` – exam queue and completion path.
- `Source/LOD/Public/GAS/EMRTags.h` and `Source/LOD/Private/GAS/EMRTags.cpp` – CT scan exam/machine/queue tags already declared.
- `Config/DefaultGameplayTags.ini` – generic exam success/failure gameplay cue tags.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` – machine interaction ability pattern.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UltrasoundMachine.cpp` – machine interaction ability pattern.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` – exam completion ability pattern.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` – exam input/RPC declarations.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` – confirm/cancel handling and mesh trace pattern.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` – patience-zero exit flow.
- `Source/LOD/Private/GAS/Attributes/EMRPatientAttributeSet.cpp` – patience clamp and exit trigger comment.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` – difficulty tier access for CT scan tuning.
- `Content/EmergencyRoom/Inputs/XRay/IMC_XRayExam.uasset` – exam input mapping context pattern.

### Existing Patterns
- Exam machines are derived from a base machine and manage patient assignment via the exam queue subsystem.
- X-Ray/Ultrasound attach the patient to a table, validate target sockets on the patient mesh, and complete exams through the queue subsystem.
- Ultrasound uses camera line-trace hits on mesh components to trigger server-side exam interactions.
- Gameplay cues are used for feedback (target found, success/failure).

### Terminology
- Exam tag = the exam type (e.g., CT scan), machine tag = machine type, queue tag = “waiting for exam.”
- Operator = the player currently running the exam.
- Target sockets = named attachment points on the patient mesh for pathology locations.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` (new) – CT scan machine actor interface and replicated state.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` (new) – CT scan machine behavior, table motion, validation, cues.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_CTScanMachine.h` (new) – ability triggered by CT scan machine interaction.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CTScanMachine.cpp` (new) – starts/stops CT scan exam on the machine.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PerformCTScan.h` (new) – ability to complete CT scan exam via event.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformCTScan.cpp` (new) – completes exam in `UEMRExamQueueSubsystem`.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` – add CT scan exam pointers, RPCs, and input handlers.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` – handle confirm/cancel for CT scan buttons.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` – add CT scan targets table accessor/property.
- `Source/LOD/Public/Data/EMRCTScanTargetData.h` – add socket name field for CT scan targets (keep existing fields).
- `Config/DefaultGameplayTags.ini` – add CT scan success/failure cue tags.
- `Content/EmergencyRoom/Gameplay/Machine/CTScan/BP_CTScanMachine.uasset` – new machine blueprint wiring meshes and settings.
- `Content/EmergencyRoom/Gameplay/Machine/CTScan/DT_CTScanTargetData.uasset` – new CT scan pathology → socket mapping.
- `Content/EmergencyRoom/Gameplay/Machine/DT_ExamQueueMapping.uasset` – add CT scan queue mapping.
- `Content/EmergencyRoom/Gameplay/Machine/DT_ExamCompletedMapping.uasset` – add CT scan completion tag mapping.
- `Content/EmergencyRoom/Gameplay/Machine/DT_ExamRequiredForPathologyMapping.uasset` – ensure CT scan is required where needed.
- `Content/EmergencyRoom/GAS/GameplayAbilities/Player/GA_Player_CTScanMachine.uasset` – GA wrapping `EMRGameplayAbility_CTScanMachine`.
- `Content/EmergencyRoom/GAS/GameplayAbilities/Player/GA_Player_PerformCTScan.uasset` – GA wrapping `EMRGameplayAbility_PerformCTScan`.
- `Content/EmergencyRoom/GAS/GameplayCues/CTScan/GC_CTScan_Success.uasset` – CT scan success cue.
- `Content/EmergencyRoom/GAS/GameplayCues/CTScan/GC_CTScan_Failure.uasset` – CT scan failure cue.

### Data Structures
```cpp
// EMRCTScanTargetData.h (extend existing struct)
USTRUCT(BlueprintType)
struct FEMRCTScanTargetData : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CTScan", meta = (Categories = "EMR.Patient.Pathology"))
    FGameplayTag PathologyTag;

    // New: single socket name per pathology.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CTScan")
    FName SocketName = NAME_None;

    // Keep existing field for forward compatibility (unused by CT scan flow).
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CTScan")
    TArray<FVector2D> TargetPoints;
};

// EMRSubsystemConfig.h (add accessor + property)
UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
UDataTable* GetCTScanTargetsFromPathologyTable() const { return CTScanTargetsFromPathologyTable; }

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems", meta = (AllowPrivateAccess = "true", RowType = "FEMRCTScanTargetData"))
TObjectPtr<UDataTable> CTScanTargetsFromPathologyTable = nullptr;

// EMRCTScanMachine.h (new actor)
UCLASS()
class LOD_API AEMRCTScanMachine : public AEMRBaseMachine
{
    GENERATED_BODY()

public:
    AEMRCTScanMachine();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void TryStartExam(AEMRPlayerCharacter* Player);
    void StopExam(AEMRPlayerCharacter* Player, bool bFromCancel);
    void HandleStartButtonPressed(AEMRPlayerCharacter* Player);
    void HandleValidateButtonPressed(AEMRPlayerCharacter* Player);
    int32 GetButtonIndexForComponent(const UPrimitiveComponent* Component) const; // 0=start, 1=validate, INDEX_NONE

protected:
    virtual void BeginPlay() override;
    virtual bool ShouldReleasePatientOnExamCompleted(FGameplayTag ExamTag) const override;

    UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Components")
    TObjectPtr<UStaticMeshComponent> TableMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Components")
    TObjectPtr<UStaticMeshComponent> LaserZoneMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Components")
    TObjectPtr<UStaticMeshComponent> StartButtonMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Components")
    TObjectPtr<UStaticMeshComponent> ValidateButtonMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Components")
    TObjectPtr<USceneComponent> PatientAttachComponent = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Components")
    TObjectPtr<UArrowComponent> OperatorLockPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Components")
    TObjectPtr<UArrowComponent> OperatorExitPoint = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Input")
    TObjectPtr<UInputMappingContext> ExamInputMappingContext = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Movement", meta = (ClampMin = "0.0"))
    float TableMoveSpeed = 60.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Movement", meta = (ClampMin = "0.0"))
    float TableReturnSpeed = 120.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Movement")
    float TableMinOffset = -80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Movement")
    float TableMaxOffset = 80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Targets", meta = (ClampMin = "0.0"))
    float TargetSocketToleranceRadius = 20.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Patient")
    FName PatientAttachSocketName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Patient")
    FName PatientMeshComponentName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Patient")
    FName PatientMeshComponentTag = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Patient")
    TObjectPtr<UAnimMontage> PatientEnterTableMontage = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag SuccessCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag FailureCueTag;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentOperator, VisibleAnywhere, Category = "EMR|CTScan|State")
    TObjectPtr<AEMRPlayerCharacter> CurrentOperator = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_AttachedPatient, VisibleAnywhere, Category = "EMR|CTScan|State")
    TObjectPtr<AEMRPatient> AttachedPatient = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_TargetSocket, VisibleAnywhere, Category = "EMR|CTScan|State")
    FName TargetSocketName = NAME_None;

    UPROPERTY(ReplicatedUsing = OnRep_TableState, VisibleAnywhere, Category = "EMR|CTScan|State")
    float TableOffset = 0.0f;

    UPROPERTY(ReplicatedUsing = OnRep_TableState, VisibleAnywhere, Category = "EMR|CTScan|State")
    bool bTableMoving = false;

    UPROPERTY(ReplicatedUsing = OnRep_TableState, VisibleAnywhere, Category = "EMR|CTScan|State")
    bool bTableReturning = false;

    UPROPERTY(ReplicatedUsing = OnRep_TableState, VisibleAnywhere, Category = "EMR|CTScan|State")
    bool bLaserActive = false;

    UFUNCTION()
    void OnRep_CurrentOperator();

    UFUNCTION()
    void OnRep_AttachedPatient();

    UFUNCTION()
    void OnRep_TargetSocket();

    UFUNCTION()
    void OnRep_TableState();

private:
    void LockOperator(AEMRPlayerCharacter* Player);
    void UnlockOperator(AEMRPlayerCharacter* Player);
    void TryAttachPatient();
    void DetachPatient(AEMRPatient* Patient);
    void RefreshTargetSocket();
    USkeletalMeshComponent* ResolvePatientMesh() const;
    USkeletalMeshComponent* ResolvePatientMeshFor(const AEMRPatient* Patient) const;
    void UpdateTableMotion(float DeltaSeconds);
    void ApplyTableOffset();
    void CacheTableBaseLocation();
    void ResetExamState(bool bKeepOperator);
    bool IsLaserOnTarget() const;
    void TriggerResultCue(bool bSuccess);
    void TryCompleteExam();
    bool TrySendExamGameplayEvent(AEMRPlayerCharacter* Operator, const FGameplayEventData& EventData);

    int32 TableDirection = 1;
    bool bHasCachedBaseLocation = false;
    FVector TableBaseWorldLocation = FVector::ZeroVector;
    TWeakObjectPtr<AEMRPatient> CachedAssignedPatient;
    TWeakObjectPtr<USkeletalMeshComponent> CachedTargetMesh;
    bool bPatientOnTable = false;
    bool bCompletionPending = false;
};

// EMRGameplayAbility_CTScanMachine (new)
UEMRGameplayAbility_CTScanMachine::UEMRGameplayAbility_CTScanMachine()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    AbilityTriggers.Add({ EMRTags::Machine::CTScan, EGameplayAbilityTriggerSource::GameplayEvent });
}

// EMRGameplayAbility_PerformCTScan (new)
UEMRGameplayAbility_PerformCTScan::UEMRGameplayAbility_PerformCTScan()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    AbilityTriggers.Add({ EMRTags::Abilities::Exam::CTScan, EGameplayAbilityTriggerSource::GameplayEvent });
}
```

### Implementation Steps
1. Add CT scan target socket support by extending `FEMRCTScanTargetData` and wiring `CTScanTargetsFromPathologyTable` in `UEMRSubsystemConfig`.
2. Create `AEMRCTScanMachine` (C++), mirroring XRay/Ultrasound patterns for patient attachment, operator lock, and exam completion.
3. Implement table motion state machine (Idle → Scanning → Returning) with replicated state and OnRep updates.
4. Scale table speed and tolerance radius using `UEMRDifficultyTuningData` via `AEMRNightShiftGameState` difficulty tier.
5. Implement socket selection from CT scan target data table (single socket per pathology) and validation against laser zone.
6. Add CT scan gameplay cues (success/failure) and fire them on the patient ASC.
7. Add CT scan machine ability (`EMRGameplayAbility_CTScanMachine`) triggered by gameplay event `EMR.Machine.CTScan`.
8. Add CT scan perform ability (`EMRGameplayAbility_PerformCTScan`) to complete exam via `UEMRExamQueueSubsystem`.
9. Extend `AEMRPlayerCharacter` with CT scan exam start/stop RPCs, active machine tracking, and confirm/cancel handling.
10. Create/assign content assets: CT scan machine BP, CT scan target data table, CT scan gameplay cues, CT scan GA assets, and update exam mapping data tables.

### WorldEvents
- Interact → `EMR.Machine.CTScan` gameplay event triggers `EMRGameplayAbility_CTScanMachine` (server-only).
- Validate success → `EMR.Abilities.Exam.CTScan` gameplay event sent to operator ASC to complete exam.
- Success/failure cues → `GameplayCue.CTScan.Success` / `GameplayCue.CTScan.Failure` executed on patient ASC.
- Exam queue updates → `UEMRExamQueueSubsystem::CompleteExamForPatient` handles completion tags and queue release.

### Critical Constraints
- All exam state mutations (table motion, validation, completion) must happen on the server.
- Cancel input must only unseat/unlock the operator and must not change table state or patient state.
- Start/Validate button presses must only be accepted from the current operator.
- Laser visibility must replicate to all clients.
- UI widgets must not drive authoritative exam logic; use RPCs or gameplay events.

### Edge Cases
- Patient leaves due to patience reaching 0 during scan: machine must detach patient, stop scanning, and reset to idle.
- No assigned patient: Start/Validate are ignored; laser stays off.
- Target socket missing or mesh not found: scanning can start, but validation always fails and logs a warning.
- Operator disconnects/cancels while scanning: scan continues; a new operator can re-enter.
- Start pressed while returning to start: ignore until return completes.
- CT scan targets table not set in subsystem config: target socket selection fails; log and prevent success.

### Acceptance Criteria
- Start/Validate mesh buttons function via confirm input while CT scan exam is active.
- Table moves along X axis during scanning and returns smoothly to start on failure.
- Laser zone is visible to all players and toggles on/off correctly.
- Success/failure cues are CT scan specific and fire on validation.
- CT scan completion marks the exam complete via the exam queue subsystem.
- Cancel exits the exam without altering table or patient state.

---

## Assumptions
- [ ] CT scan target data table will be authored with one socket per pathology.
- [ ] The CT scan machine blueprint will set `MachineTypeTag` to `EMR.Machine.CTScan`.
- [ ] Player startup abilities include the new CT scan machine ability and CT scan perform ability.
- [ ] CT scan gameplay cue assets will be authored and mapped to the new cue tags.
- [ ] Only one CT scan-required pathology is present per patient (if not, a random one is selected).
- [ ] World widget interaction trace channel matches button collision channel (same as Ultrasound slider selection).

---

## Rejected Approaches

### Approach: Use widget-space CT scan targets (FVector2D)
**Tried**: Considered reusing `TargetPoints` to drive a UI-based minigame.
**Failed because**: Requirement is mesh sockets on patient body and in-world laser zone.
**Lesson**: Use socket-based targeting consistent with XRay/Ultrasound patterns.

### Approach: Use world widget buttons instead of mesh buttons
**Tried**: Considered UWidgetComponent buttons for Start/Validate.
**Failed because**: Requirement explicitly calls for mesh buttons and existing mesh trace pattern (Ultrasound sliders) already exists.
**Lesson**: Reuse mesh component line-trace selection for button presses.

---

## Prototype Validation

### Round 1
**Tested**: Prototype helper to select CT scan target socket from patient pathologies using subsystem config table.
**Worked**: Retrieval flow matches Ultrasound pattern (patient pathologies → data table → socket name).
**Failed**: `UEMRSubsystemConfig` lacks CT scan targets accessor; `FEMRCTScanTargetData` lacks a socket field.
**Wrong Assumptions**: CT scan targets table was not yet wired into subsystem config.
**Spec Changes**: Added CT scan targets accessor and socket name field requirements.

### Round 2
**Tested**: Prototype line-trace selection against mesh buttons using the existing world widget trace channel.
**Worked**: Multi-trace selection pattern matches Ultrasound slider selection and can identify button components.
**Failed**: None (pattern is consistent with existing input flow).
**Wrong Assumptions**: None.
**Spec Changes**: Added explicit assumption about trace channel alignment and noted Start-while-returning behavior.

---

## Changelog

### v0
- Initial draft requirements and context notes.

### v1
- Added technical specs, assumptions, rejected approaches, and prototype validation notes.

### v2
- Refined implementation steps, edge cases, and added second prototype validation round.

---

## Blocker
