go# Feature: Create Ultrasound Exam

## Status: READY

## Requirements

### Problem
Players need an ultrasound exam that feels hands‑on and physical, where they position a probe on the patient and actively clean up the scan to validate the exam.

### What the Player Can Do
- Interact with the ultrasound machine to start the exam and be locked in place with dedicated exam controls.
- Move a handheld probe across the patient’s skin surface using inputs, like real‑world ultrasound usage.
- Reach the correct target location on the patient and have the probe snap/lock into that spot.
- After locking onto the target, adjust three sliders until the ultrasound image is “clean” to validate the exam.
- Cancel at any time to exit the exam and regain control; the patient remains on the table in the same exam state unless their patience reaches 0.

### Acceptance Criteria
- Interacting with the ultrasound machine starts the exam, locks the player in position, and enables exam‑specific controls.
- The probe stays on the patient’s skin surface while the player moves it.
- The target location is chosen from the pathology’s available sockets; the player only needs to find one target.
- When the probe reaches the target, it snaps/locks and the slider phase activates.
- The machine screen shows a noisy ultrasound view and three sliders the player can adjust after the probe locks.
- The slider “correct” values are randomized for each new patient assigned to the machine.
- The exam validates only after the probe is locked and the three sliders are tuned to their correct values.
- Cancelling exits immediately, restores normal controls, and leaves the patient on the table; if the patient’s patience reaches 0, they leave via the existing out‑of‑patience flow.

### Out of Scope
- Creating or authoring new meshes, animations, videos, audio, or UI art assets (assumed to be provided).
- Changes to unrelated machine behavior or patient flow outside the ultrasound exam.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `specs/xray-machine-exam.md` - Prior exam spec with locking, input IMC, target sockets, and completion flow.
- `Source/LOD/Public/Interaction/EMRBaseMachine.h` - Base machine behavior for patient assignment and interaction events.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Exam machine with operator lock points, patient attachment, and target validation hooks.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Concrete flow for locking player, validating target sockets, and completing exams.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Exam input mapping context and RPC entry points.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - X‑ray exam input handling, IMC add/remove, cancel flow.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` - Player anim variables available to AnimBP.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` - Updates anim state each tick.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_Interact.h` - Interaction ability entry point.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` - Server‑side exam completion via ExamQueueSubsystem.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - Exam queue ownership and completion.
- `Source/LOD/Public/Data/EMRXRayTargetData.h` - Pathology → socket mapping pattern.
- `Source/LOD/Public/Data/EMRExamRequirementsForPathologyMapping.h` - Pathology → required exams mapping.
- `Source/LOD/Public/GAS/EMRTags.h` and `Config/DefaultGameplayTags.ini` - Existing exam/machine gameplay tags.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_XRayMachine.h` and `.cpp` - Machine‑interaction ability pattern.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` and `.cpp` - Subsystem config data tables (add ultrasound target table).
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Patient mesh access and patience‑driven exit flow.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientDetailWidget.h` - Ultrasound exam selection button wiring.
- `Content/EmergencyRoom/Characters/Player/MHC_Player_001/BP_MHC_Player_001.uasset` - Player BP/AnimBP hook point for ultrasound arm IK.
- `Content/MetaHumans/Common/Female/Medium/NormalWeight/Body/metahuman_base_skel.uasset` - Physics asset/profile for physical animation on player arm.

### Existing Patterns
- Exam machines use `AEMRBaseMachine` + interaction ability → gameplay event → server‑only exam ability for completion.
- X‑ray locks the player at an operator point, adds an exam IMC on the client, and routes input to the machine via RPCs.
- Target sockets for exams are defined per pathology in a data table and unioned for the patient.

### Terminology
- IMC: Input Mapping Context (exam‑specific input set).
- Operator: the player currently using the machine.
- Target sockets: named locations on the patient mesh used for exam validation.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRUltrasoundTargetData.h` (new) - Pathology → ultrasound socket mapping row.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` (modify) - Add ultrasound targets data table reference + getter.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` (new) - Ultrasound machine actor definition.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` (new) - Ultrasound exam flow, probe movement, slider phase.
- `Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h` (new) - In‑world slider selection widget.
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` (new) - Widget selection → server RPC bridge.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UltrasoundMachine.h` (new) - Ability to start/stop ultrasound exam via machine event.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UltrasoundMachine.cpp` (new) - Ability implementation.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PerformUltrasound.h` (new) - Exam completion ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformUltrasound.cpp` (new) - Completes exam via ExamQueueSubsystem.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` (modify) - Ultrasound input actions, RPCs, active machine state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` (modify) - Bind ultrasound inputs + cancel handling.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h` (modify) - Add ultrasound hand target anim variables.
- `Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.cpp` (modify) - Populate ultrasound anim variables from player state.
- `Config/DefaultGameplayTags.ini` (modify, optional) - Add gameplay cue tags if ultrasound uses target‑found cues.
- `Content/EmergencyRoom/Characters/Player/MHC_Player_001/BP_MHC_Player_001.uasset` (editor) - Add IK/ControlRig nodes for ultrasound hand target.
- `Content/MetaHumans/Common/Female/Medium/NormalWeight/Body/metahuman_base_skel.uasset` (editor) - Add physical animation profile for right arm.
- `Content/` assets (editor) - Ultrasound targets DataTable, Ultrasound machine BP, input mapping context + actions, ultrasound screen material/video, slider UI visuals.

### Data Structures
```cpp
// Source/LOD/Public/Data/EMRUltrasoundTargetData.h
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataTable.h"
#include "EMRUltrasoundTargetData.generated.h"

USTRUCT(BlueprintType)
struct LOD_API FEMRUltrasoundTargetData : public FTableRowBase
{
    GENERATED_BODY()

    /** Pathology that requires these ultrasound socket targets. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Ultrasound", meta = (Categories = "EMR.Patient.Pathology"))
    FGameplayTag PathologyTag;

    /** Socket names on the patient skeletal mesh to target. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Ultrasound")
    TArray<FName> SocketNames;
};
```

```cpp
// Source/LOD/Public/Interaction/EMRUltrasoundMachine.h
UCLASS()
class LOD_API AEMRUltrasoundMachine : public AEMRBaseMachine
{
    GENERATED_BODY()

public:
    AEMRUltrasoundMachine();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void TryStartExam(class AEMRPlayerCharacter* Player);
    void StopExam(class AEMRPlayerCharacter* Player, bool bFromCancel);
    void SetMoveInput(class AEMRPlayerCharacter* Player, float InputX, float InputY);
    void SetActiveSlider(class AEMRPlayerCharacter* Player, int32 SliderIndex);
    void SetSliderAdjustInput(class AEMRPlayerCharacter* Player, float InputValue);

    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound|State")
    AEMRPlayerCharacter* GetCurrentOperator() const { return CurrentOperator; }

protected:
    virtual void BeginPlay() override;
    virtual bool ShouldReleasePatientOnExamCompleted(FGameplayTag ExamTag) const override;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
    TObjectPtr<UArrowComponent> OperatorLockPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
    TObjectPtr<UArrowComponent> OperatorExitPoint = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Components")
    TObjectPtr<USceneComponent> PatientAttachComponent = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
    TObjectPtr<UStaticMeshComponent> ProbeMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
    TObjectPtr<UStaticMeshComponent> MonitorScreenMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Components")
    TObjectPtr<UWidgetComponent> SliderWidgetComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Components")
    TSubclassOf<UUserWidget> SliderWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Input")
    TObjectPtr<UInputMappingContext> ExamInputMappingContext = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe")
    FName ProbeAttachSocketName = TEXT("hand_rSocket");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe")
    FTransform ProbeAttachOffset;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe", meta = (ClampMin = "0.0"))
    float ProbeMoveSpeed = 40.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe")
    FVector2D ProbeLocalBounds = FVector2D(40.0f, 40.0f);

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Probe")
    float ProbeSurfaceTraceHeight = 30.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Targets", meta = (ClampMin = "0.0"))
    float TargetSocketToleranceRadius = 8.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Sliders")
    float SliderMinValue = 0.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Sliders")
    float SliderMaxValue = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Sliders", meta = (ClampMin = "0.0"))
    float SliderAdjustSpeed = 0.25f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Sliders", meta = (ClampMin = "0.0"))
    float SliderTolerance = 0.05f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Screen")
    TObjectPtr<UMaterialInterface> UltrasoundScreenMaterial = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Screen")
    FName NoiseParamName = TEXT("NoiseAmount");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Screen")
    FName Slider1ParamName = TEXT("Slider1");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Screen")
    FName Slider2ParamName = TEXT("Slider2");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Screen")
    FName Slider3ParamName = TEXT("Slider3");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Patient")
    FName PatientAttachSocketName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Patient")
    FName PatientMeshComponentName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Patient")
    FName PatientMeshComponentTag = NAME_None;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentOperator, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    TObjectPtr<AEMRPlayerCharacter> CurrentOperator = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_AttachedPatient, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    TObjectPtr<class AEMRPatient> AttachedPatient = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_TargetSocket, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FName TargetSocketName = NAME_None;

    UPROPERTY(ReplicatedUsing = OnRep_ProbeLocked, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    bool bProbeLocked = false;

    UPROPERTY(ReplicatedUsing = OnRep_ProbeTransform, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FVector ProbeWorldLocation = FVector::ZeroVector;

    UPROPERTY(ReplicatedUsing = OnRep_ProbeTransform, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FRotator ProbeWorldRotation = FRotator::ZeroRotator;

    UPROPERTY(ReplicatedUsing = OnRep_Sliders, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FVector SliderTargets = FVector::ZeroVector;

    UPROPERTY(ReplicatedUsing = OnRep_Sliders, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FVector SliderCurrents = FVector::ZeroVector;

    UPROPERTY(ReplicatedUsing = OnRep_Sliders, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    float SliderNoiseAmount = 1.0f;

    UPROPERTY(ReplicatedUsing = OnRep_ActiveSlider, VisibleAnywhere, Category = "EMR|Ultrasound|State")
    int32 ActiveSliderIndex = 0;

    UFUNCTION()
    void OnRep_CurrentOperator();

    UFUNCTION()
    void OnRep_AttachedPatient();

    UFUNCTION()
    void OnRep_TargetSocket();

    UFUNCTION()
    void OnRep_ProbeLocked();

    UFUNCTION()
    void OnRep_ProbeTransform();

    UFUNCTION()
    void OnRep_Sliders();

    UFUNCTION()
    void OnRep_ActiveSlider();

private:
    void LockOperator(AEMRPlayerCharacter* Player);
    void UnlockOperator(AEMRPlayerCharacter* Player);
    void AttachProbeToOperator(AEMRPlayerCharacter* Player);
    void DetachProbe();
    void TryAttachPatient();
    void DetachPatient(AEMRPatient* Patient);
    void RefreshTargetSocket();
    void UpdateProbePosition(float DeltaSeconds);
    void ApplyProbeTransform();
    void ValidateProbeTarget();
    void UpdateSliderPhase(float DeltaSeconds);
    void UpdateScreenMaterial();
    void TryCompleteExam();
    void ResetExamState(bool bKeepOperator);
    bool TrySendExamGameplayEvent(AEMRPlayerCharacter* Operator, const FGameplayEventData& EventData);
    USkeletalMeshComponent* ResolvePatientMesh() const;
    class UEMRUltrasoundSliderWidget* ResolveSliderWidget() const;
    void RefreshSliderWidget();
    void UpdateSliderWidgetOwner();
    void InitializeScreenMaterial();
    float GetSliderValueByIndex(const FVector& Values, int32 Index) const;
    void SetSliderValueByIndex(FVector& Values, int32 Index, float Value) const;
    float ComputeSliderNoise() const;
    void UpdateOperatorHandTarget();

    FVector2D ProbeInputAxis = FVector2D::ZeroVector;
    FVector2D ProbeLocalOffset = FVector2D::ZeroVector;
    float SliderAdjustInput = 0.0f;

    bool bPatientOnTable = false;
    bool bHasCachedPatientTransform = false;
    bool bCompletionPending = false;
    FTransform CachedPatientTransform;
    TWeakObjectPtr<AEMRPatient> CachedPatientTransformOwner;
    TWeakObjectPtr<AEMRPatient> CachedAssignedPatient;
    TWeakObjectPtr<AEMRPlayerCharacter> CachedPreviousOperator;
    TWeakObjectPtr<USkeletalMeshComponent> CachedTargetMesh;
    TObjectPtr<UMaterialInstanceDynamic> MonitorMaterialInstance = nullptr;
    mutable TWeakObjectPtr<class UEMRUltrasoundSliderWidget> CachedSliderWidget;
};
```

```cpp
// Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h
UCLASS()
class LOD_API UEMRUltrasoundSliderWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void InitializeForMachine(class AEMRUltrasoundMachine* InMachine);

protected:
    UFUNCTION()
    void HandleSlider1Clicked();

    UFUNCTION()
    void HandleSlider2Clicked();

    UFUNCTION()
    void HandleSlider3Clicked();

    void HandleSliderClicked(int32 SliderIndex);

    TWeakObjectPtr<class AEMRUltrasoundMachine> OwningMachine;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRSubsystemConfig.h (additions)
UFUNCTION(BlueprintPure, Category = "EMR|Subsystems")
UDataTable* GetUltrasoundTargetsFromPathologyTable() const { return UltrasoundTargetsFromPathologyTable; }

private:
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Subsystems",
    meta = (AllowPrivateAccess = "true", RowType = "FEMRUltrasoundTargetData"))
TObjectPtr<UDataTable> UltrasoundTargetsFromPathologyTable = nullptr;
```

```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UltrasoundMachine.h
UCLASS()
class LOD_API UEMRGameplayAbility_UltrasoundMachine : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_UltrasoundMachine();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
};
```

```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PerformUltrasound.h
UCLASS()
class LOD_API UEMRGameplayAbility_PerformUltrasound : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_PerformUltrasound();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h (additions)
UFUNCTION(Server, Reliable)
void Server_SetUltrasoundMoveInput(class AEMRUltrasoundMachine* Machine, float InputX, float InputY);

UFUNCTION(Server, Reliable)
void Server_SetUltrasoundActiveSlider(class AEMRUltrasoundMachine* Machine, int32 SliderIndex);

UFUNCTION(Server, Reliable)
void Server_SetUltrasoundSliderAdjust(class AEMRUltrasoundMachine* Machine, float InputValue);

UFUNCTION(Server, Reliable)
void Server_RequestUltrasoundExit(class AEMRUltrasoundMachine* Machine);

UFUNCTION(Client, Reliable)
void Client_BeginUltrasoundExam(class AEMRUltrasoundMachine* Machine, UInputMappingContext* ExamIMC);

UFUNCTION(Client, Reliable)
void Client_EndUltrasoundExam(class AEMRUltrasoundMachine* Machine);
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h (ultrasound arm additions)
UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
bool IsUltrasoundExamActive() const { return bUltrasoundExamActive; }

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
FVector GetUltrasoundHandTargetLocation() const { return UltrasoundHandTargetLocation; }

UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
FRotator GetUltrasoundHandTargetRotation() const { return UltrasoundHandTargetRotation; }

void SetUltrasoundHandTarget(const FVector& WorldLocation, const FRotator& WorldRotation);
void ClearUltrasoundHandTarget();
void BeginUltrasoundArmPhysics();
void EndUltrasoundArmPhysics();

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Physics")
FName UltrasoundArmRootBone = TEXT("upperarm_r");

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Physics")
FName UltrasoundPhysicalAnimationProfile = TEXT("UltrasoundArm");

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Physics", meta = (ClampMin = "0.0"))
float UltrasoundPhysicalStrength = 1.0f;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Physics")
TObjectPtr<UPhysicalAnimationComponent> UltrasoundPhysicalAnimationComponent = nullptr;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
bool bUltrasoundExamActive = false;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
FVector UltrasoundHandTargetLocation = FVector::ZeroVector;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
FRotator UltrasoundHandTargetRotation = FRotator::ZeroRotator;
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerAnimInstance.h (additions)
UPROPERTY(BlueprintReadOnly, Category = "Ultrasound")
bool bUltrasoundExamActive = false;

UPROPERTY(BlueprintReadOnly, Category = "Ultrasound")
FVector UltrasoundHandTargetLocation = FVector::ZeroVector;

UPROPERTY(BlueprintReadOnly, Category = "Ultrasound")
FRotator UltrasoundHandTargetRotation = FRotator::ZeroRotator;
```

### Implementation Steps
1. Add `FEMRUltrasoundTargetData` and create a DataTable asset for pathology → ultrasound sockets.
2. Extend `UEMRSubsystemConfig` with `UltrasoundTargetsFromPathologyTable` and a getter.
3. Implement `AEMRUltrasoundMachine`:
   - Replicated state: operator, attached patient, probe transform/lock, target socket, slider targets/currents/noise.
   - Lock operator in place at `OperatorLockPoint` without seating (no `SetIsSeated` or seated camera).
   - Disable movement while allowing camera look; restore movement on exit.
   - Probe attach/detach to operator hand; preserve editor scale and offset.
   - Patient attach/detach to table and cached patient handling (mirror X‑ray).
   - Probe movement on server using input axis, clamped bounds, and surface projection (closest‑point or line trace).
   - After computing `ProbeWorldLocation/Rotation`, call `UpdateOperatorHandTarget` so the player arm tracks the probe.
   - On clients, skip overwriting probe transform for the local operator if the probe is hand‑attached; rely on arm IK/physics instead.
   - Target socket selection (single socket from union of pathology sockets).
   - Slider phase activation only after probe lock.
   - Slider selection comes from in‑world widget clicks (Confirm input + center‑screen interaction).
   - Exam completion via gameplay event; release patient only on completion.
4. Implement `UEMRUltrasoundSliderWidget`:
   - Bind three clickable areas/buttons to `HandleSliderClicked`.
   - On click, call `AEMRPlayerCharacter::Server_SetUltrasoundActiveSlider` with the owning machine and index.
   - Disable input/visuals when probe is not locked.
5. Add ultrasound machine gameplay ability triggered by `EMR.Machine.Ultrasound`.
6. Add ultrasound exam completion ability triggered by `EMR.Abilities.Exam.Ultrasound`.
7. Update `AEMRPlayerCharacter`:
    - Store active ultrasound machine + IMC.
    - Bind ultrasound movement and slider inputs.
    - Add physical animation component + settings for ultrasound arm control.
    - On `Client_BeginUltrasoundExam`, enable ultrasound arm physics; on `Client_EndUltrasoundExam`, disable and clear targets.
    - Track `UltrasoundHandTargetLocation/Rotation` for AnimBP consumption.
8. Update `UEMRPlayerAnimInstance` and AnimBP:
    - Expose ultrasound hand target + active flag to the AnimBP.
    - Add IK/ControlRig (e.g., TwoBoneIK or Control Rig) that drives the right hand toward `UltrasoundHandTarget`.
9. Add/author assets:
   - Ultrasound machine BP with components wired (lock points, probe mesh, screen mesh).
   - Ultrasound IMC + input actions for probe movement and slider adjustments.
   - Ultrasound screen material/video and slider visuals (material parameters).
   - Add a Physical Animation profile (e.g., `UltrasoundArm`) to the player physics asset for right‑arm bones.
   - Update exam queue mapping, exam requirements mapping, and machine completion mapping to include ultrasound.

### WorldEvents
- Interaction with ultrasound machine sends gameplay event `EMR.Machine.Ultrasound` (via `AEMRBaseMachine::GetInteractionEventData`), activating `UEMRGameplayAbility_UltrasoundMachine` on the server.
- Exam completion sends gameplay event `EMR.Abilities.Exam.Ultrasound` to the operator ASC, activating `UEMRGameplayAbility_PerformUltrasound` which calls `UEMRExamQueueSubsystem::CompleteExamForPatient`.
- Patient navigation uses `EMR.GMS.AI.Navigation.MoveToUltrasound` and queue tag `EMR.Patient.ExamQueue.WaitingForUltrasound` via existing ExamQueueSubsystem mappings.
- Slider selection is a client‑side world widget click (Confirm input) that triggers a server RPC to set `ActiveSliderIndex` on the machine.

### GAS Integration
- Use gameplay events + GAS abilities for exam start/stop and completion (no direct queue completion from UI code).
- If visual/audio feedback is needed for probe lock or exam completion, prefer GameplayCue tags triggered by the patient ASC.

### Critical Constraints
- Server‑authoritative state only: probe transform, target socket, slider targets/currents, and exam completion occur on the server; clients only send inputs.
- Ultrasound operator must NOT be seated (no `SetIsSeated`, no seated camera); only lock movement and allow camera look.
- Ultrasound operator right arm/hand must be physics‑driven toward the probe target (Physical Animation + IK/ControlRig).
- Cancelling must NOT release or reset the patient; they remain on the table until exam completion or patience hits 0.
- Slider inputs are ignored until the probe is locked to the target socket.
- Slider adjust input modifies only the currently selected slider.
- Slider selection uses Confirm input with center‑screen world widget interaction (no per‑slider input bindings).
- Do not mutate gameplay state from UI; UI only reflects replicated machine state.
- All new UPROPERTY categories use parent `EMR`.
- Probe mesh scale is authored in editor; do not modify scale at runtime.

### Edge Cases
- No patient assigned: allow operator to enter standby; probe/slider phases stay inactive.
- Patient has no pathologies or no ultrasound sockets: deny exam start and log warnings.
- Patient mesh missing or has no collision: probe stays at last valid position; log and block snap.
- Operator disconnects or machine becomes invalid: detach probe, clear operator, and restore input mapping.
- Patient leaves due to patience 0 mid‑exam: detach patient and reset machine state without completing the exam.
- Confirm input hits no slider widget: selection remains unchanged.
- Physical animation profile or required arm bone missing: log error and deny exam start (do not enter ultrasound state).

### Acceptance Criteria
- Starting the ultrasound exam locks the operator in place (not seated), attaches the probe, and enables exam IMC while allowing camera look.
- Operator right arm/hand is physics‑driven toward the probe target during the exam.
- Probe moves along the patient surface within bounds and snaps to a valid target socket.
- Slider phase only starts after probe lock; three sliders change the noise on the ultrasound screen.
- Player selects a slider by aiming at it with the center of the screen and pressing Confirm.
- Slider targets are randomized per patient and persist through cancel/re‑enter.
- Exam completes only after probe lock + sliders within tolerance, then patient is released.
- Cancelling exits immediately, restores normal controls, and keeps patient on the table unless patience reaches 0.

---

## Assumptions
- [x] `USkeletalMeshComponent::GetClosestPointOnCollision` is available in UE 5.7 and usable for surface projection.
- [x] `UStaticMeshComponent::CreateDynamicMaterialInstance` supports runtime parameter updates for the screen material.
- [x] `UPhysicalAnimationComponent` + `SetAllBodiesBelowSimulatePhysics` are available in UE 5.7 for arm physics.
- [ ] Patient skeletal mesh has collision/physics asset enabled so closest‑point or line‑trace projection works.
- [ ] Player mesh has a valid hand socket matching `ProbeAttachSocketName` (default `hand_rSocket`).
- [ ] Player skeleton uses the expected right‑arm root bone name (default `upperarm_r`) for physics setup.
- [ ] Player physics asset defines a Physical Animation profile (e.g., `UltrasoundArm`) for right‑arm bodies.
- [ ] Player AnimBP has an IK/ControlRig chain that consumes `UltrasoundHandTargetLocation/Rotation`.
- [ ] Ultrasound screen material exposes parameters matching `NoiseParamName` and slider param names.
- [ ] Slider widget is configured to be hit by world widget interaction (collision + visibility).
- [ ] Exam queue mappings and exam requirements include Ultrasound entries in data assets.

---

## Rejected Approaches

### Approach: Subclass `AEMRXRayMachine`
**Tried**: Considered inheriting to reuse seating and patient attach logic.  
**Failed because**: X‑ray class tightly couples X‑ray head movement, monitor capture, and socket validation for multiple targets, making ultrasound‑specific probe/slider phases awkward and brittle.  
**Lesson**: Use a dedicated ultrasound machine with only the shared patterns copied explicitly.

### Approach: Dedicated per‑slider inputs
**Tried**: Considered mapping each slider to its own input action (no selection step).  
**Failed because**: The updated requirement needs Confirm + center‑screen selection like other world widgets.  
**Lesson**: Use world widget interaction for slider selection and keep Up/Down inputs for adjustment.

### Approach: Server‑authoritative ragdoll/physics replication for the arm
**Tried**: Considered simulating the arm on the server and replicating bone physics to clients.  
**Failed because**: Bone‑level replication is heavy and unnecessary; the exam only needs authoritative probe target data.  
**Lesson**: Keep server authoritative on probe target and drive arm physics locally using that target.

### Approach: Physics‑constrained probe actor driving the hand
**Tried**: Considered turning the probe into a physics actor and constraining it to the hand.  
**Failed because**: Adds constraint complexity and fights with IK/physical animation; redundant with a simple target‑driven arm.  
**Lesson**: Keep the probe as a target and drive the hand toward it.

---

## Prototype Validation

### Round 1
**Tested**: Probe surface projection and hand‑socket attachment using `GetClosestPointOnCollision` and `AttachToComponent`.  
**Worked**: UE 5.7 exposes `USkeletalMeshComponent::GetClosestPointOnCollision` and `FAttachmentTransformRules::SnapToTargetNotIncludingScale` for probe attachment.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Committed to surface projection via closest‑point/trace and attach‑to‑hand workflow.

### Round 2
**Tested**: Screen material updates via `UStaticMeshComponent::CreateDynamicMaterialInstance` and scalar parameter setters.  
**Worked**: Dynamic material parameter updates are available for runtime noise/slider visualization.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Locked in material‑parameter driven slider UI instead of a widget interaction flow.

### Round 3
**Tested**: Physical animation component API usage (`UPhysicalAnimationComponent`, `SetAllBodiesBelowSimulatePhysics`, `SetAllBodiesBelowPhysicsBlendWeight`) and profile application on right‑arm bones.  
**Worked**: UE 5.7 exposes the needed APIs and profile‑application calls; temporary code compiled conceptually against engine headers.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Added ultrasound arm physics setup and AnimBP/physics asset requirements.

### Round 4
**Tested**: Machine → player hand‑target wiring (`AEMRUltrasoundMachine::OnRep_ProbeTransform` calling `AEMRPlayerCharacter::SetUltrasoundHandTarget`).  
**Worked**: Call path is viable with current includes and ownership assumptions.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Locked in `UpdateOperatorHandTarget` as part of probe replication flow.

---

## User Feedback
+- Physics-driven hand/arm movement controlled by probe input (Surgeon Simulator style), not a simple socket-attached probe.

---

## Changelog

### v0
- Initial draft

### v1
- Added ultrasound technical specs, data structures, and flow details
- Documented prototype validations and rejected approaches

### v2
- Added subsystem config and player input details
- Clarified probe/slider input data and surface projection step

### v3
- Updated slider input flow to use selection + up/down adjust

### v4
- Switched slider selection to Confirm + center‑screen world widget click
- Added ultrasound slider widget class and selection RPC flow

### v5
- Added explicit GAS usage guidance for ultrasound exam flow

### v6
- Added physics‑driven arm/hand control requirements and AnimBP/physics asset updates
- Clarified non‑seated operator lock behavior for ultrasound exam

### v7
- Added probe → hand target wiring notes and expanded physics assumptions

---

## Blocker
