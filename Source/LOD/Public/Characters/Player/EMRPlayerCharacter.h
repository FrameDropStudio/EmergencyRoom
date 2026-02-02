#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Engine/EngineTypes.h"
#include "Engine/NetSerialization.h"
#include "GameplayTagContainer.h"
#include "GAS/EMRGASConfig.h"
#include "Interfaces/EMRSeatedAnimationInterface.h"
#include "LOD/EMRCollisionChannels.h"

#include "EMRPlayerCharacter.generated.h"

class UGameplayAbility;
class UAbilitySystemComponent;
class UEMRPlayerSystemGenerics;
class UEMRInventoryComponent;
class UEMRTeamAttributeSet;
class UEMRCameraAimComponent;
class USceneComponent;
struct FInputActionValue;
struct FGameplayAbilityInputBinds;
enum class EER_RunPhase : uint8;

class UEMRPatientAttributeSet;
class UEMRAbilitySystemComponent;
class UInputMappingContext;
class UCameraComponent;
class USpringArmComponent;
class USkeletalMeshComponent;
class UInputAction;
class UEMRInteractableDetectionComponent;
class UChildActorComponent;
class UWidgetInteractionComponent;
class UWidgetComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UDecalComponent;
class UEMRItemPlacementComponent;
class UUserWidget;
struct FTimerHandle;
class AActor;
class AEMRReceptionMachine;
class AEMRXRayMachine;
class AEMRUltrasoundMachine;
class AEMRCTScanMachine;
class AEMRIntravenousMedicationStand;
class AEMRLabAnalyzerMachine;
class AEMRLabAnalyzerTube;
class AEMRItemDispenser;
class AEMRHubTabletActor;
class AEMROxygenMachine;
class AEMROxygenMask;
class AEMRNightShiftGameState;
struct FHitResult;
enum class EEMRItemDispenserButtonType : uint8;




UCLASS()
class AEMRPlayerCharacter : public ACharacter, public IEMRSeatedAnimationInterface
{
        GENERATED_BODY()

public:
    AEMRPlayerCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void PawnClientRestart() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void OnRep_PlayerState() override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UAbilitySystemComponent* GetAbilitySystemComponent() const;

	bool TryHandleHoveredWidgetInteract(UWidgetComponent* TargetWidget);
	
    UFUNCTION(BlueprintCallable, Category = "EMR|Movement")
    void SetIsSeated(bool bInIsSeated);

    UFUNCTION(BlueprintCallable, Category = "EMR|Movement")
    void SetSeatedRotateBodyWithCamera(bool bEnable);

    UFUNCTION(BlueprintPure, Category = "EMR|Movement")
    bool IsSeated() const { return bIsSeated; }

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "EMR|Movement")
    void SetSeatedAnimationTag(const FGameplayTag& InTag);

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "EMR|Movement")
    FGameplayTag GetSeatedAnimationTag() const;

    virtual void SetSeatedAnimationTag_Implementation(const FGameplayTag& InTag) override;
    virtual FGameplayTag GetSeatedAnimationTag_Implementation() const override;

    UFUNCTION(BlueprintPure, Category = "EMR|View")
    USkeletalMeshComponent* GetPlayerMeshComponentForSeating() const;


    UFUNCTION(BlueprintPure, Category = "EMR|View")
    FVector GetLookTargetLocation() const { return LookTargetLocation; }

    void HandleToggleWatchAbility();

    UFUNCTION(Server, Reliable)
    void ServerSetIsSeated(bool bInIsSeated);

    UFUNCTION(Server, Reliable)
    void ServerSetLookTargetLocation(const FVector& InLocation);

    UFUNCTION(Server, Reliable)
    void Server_RequestReceptionUnseat(AEMRReceptionMachine* ReceptionMachine);

    UFUNCTION(Server, Reliable)
    void Server_SetXRayMoveInput(AEMRXRayMachine* Machine, float InputX, float InputY);

    UFUNCTION(Server, Reliable)
    void Server_RequestXRayExit(AEMRXRayMachine* Machine);

    UFUNCTION(Server, Reliable)
    void Server_SetUltrasoundMoveInput(AEMRUltrasoundMachine* Machine, float InputX, float InputY);

    UFUNCTION(Server, Reliable)
    void Server_SetUltrasoundActiveSlider(AEMRUltrasoundMachine* Machine, int32 SliderIndex);

    UFUNCTION(Server, Reliable)
    void Server_SetUltrasoundSliderAdjust(AEMRUltrasoundMachine* Machine, float InputValue);

    UFUNCTION(Server, Reliable)
    void Server_RequestUltrasoundExit(AEMRUltrasoundMachine* Machine);

    UFUNCTION(Server, Reliable)
    void Server_NotifyUltrasoundCompletionCueFinished(AEMRUltrasoundMachine* Machine, bool bCanceled);

    UFUNCTION(Server, Reliable)
    void Server_RequestCTScanExit(AEMRCTScanMachine* Machine);

    UFUNCTION(Server, Reliable)
    void Server_HandleCTScanButtonPressed(AEMRCTScanMachine* Machine, int32 ButtonIndex);

    UFUNCTION(Server, Reliable)
    void Server_RequestIVStandExit(AEMRIntravenousMedicationStand* Stand);

    UFUNCTION(Server, Reliable)
    void Server_HandleIVStandConfirm(AEMRIntravenousMedicationStand* Stand);

    UFUNCTION(Server, Reliable)
    void Server_RequestOxygenMachineExit(AEMROxygenMachine* Machine);

    UFUNCTION(Server, Reliable)
    void Server_RequestOxygenMaskReturn(AEMROxygenMask* Mask);

    UFUNCTION(Server, Reliable)
    void Server_RequestLabAnalyzerExit(AEMRLabAnalyzerMachine* Machine);

    UFUNCTION(Server, Reliable)
    void Server_HandleLabAnalyzerStartPressed(AEMRLabAnalyzerMachine* Machine);

    UFUNCTION(Server, Reliable)
    void Server_HandleLabAnalyzerLidPressed(AEMRLabAnalyzerMachine* Machine);

    UFUNCTION(Server, Reliable)
    void Server_HandleLabAnalyzerTestButtonPressed(AEMRLabAnalyzerMachine* Machine, FGameplayTag TestTag);

    UFUNCTION(Server, Reliable)
    void Server_HandleItemDispenserButtonPressed(AEMRItemDispenser* Dispenser, EEMRItemDispenserButtonType ButtonType, int32 Digit);

    UFUNCTION(Server, Reliable)
    void Server_HandleConfirmInteraction(const FVector_NetQuantize& ViewLocation,
                                         const FVector_NetQuantizeNormal& ViewDirection);


    UFUNCTION(Client, Reliable)
    void Client_BeginXRayExam(AEMRXRayMachine* Machine, UInputMappingContext* ExamIMC);

    UFUNCTION(Client, Reliable)
    void Client_EndXRayExam(AEMRXRayMachine* Machine);

    UFUNCTION(Client, Reliable)
    void Client_BeginUltrasoundExam(AEMRUltrasoundMachine* Machine, UInputMappingContext* ExamIMC);

    UFUNCTION(Client, Reliable)
    void Client_EndUltrasoundExam(AEMRUltrasoundMachine* Machine);

    UFUNCTION(Client, Reliable)
    void Client_BeginCTScanExam(AEMRCTScanMachine* Machine, UInputMappingContext* ExamIMC);

    UFUNCTION(Client, Reliable)
    void Client_EndCTScanExam(AEMRCTScanMachine* Machine);

    UFUNCTION(Client, Reliable)
    void Client_BeginIVTreatment(AEMRIntravenousMedicationStand* Stand, UInputMappingContext* ExamIMC);

    UFUNCTION(Client, Reliable)
    void Client_EndIVTreatment(AEMRIntravenousMedicationStand* Stand);

    UFUNCTION(Client, Reliable)
    void Client_BeginOxygenMove(AEMROxygenMachine* Machine);

    UFUNCTION(Client, Reliable)
    void Client_EndOxygenMove(AEMROxygenMachine* Machine);

    UFUNCTION(Client, Reliable)
    void Client_BeginLabAnalyzerExam(AEMRLabAnalyzerMachine* Machine, UInputMappingContext* ExamIMC);

    UFUNCTION(Client, Reliable)
    void Client_EndLabAnalyzerExam(AEMRLabAnalyzerMachine* Machine);


    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    bool IsUltrasoundExamActive() const { return bUltrasoundExamActive; }

    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    FVector GetUltrasoundHandTargetLocation() const { return UltrasoundHandTargetLocation; }

    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    FRotator GetUltrasoundHandTargetRotation() const { return UltrasoundHandTargetRotation; }

    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    FVector GetUltrasoundHandTargetLocationCS() const { return UltrasoundHandTargetLocationCS; }

    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    FRotator GetUltrasoundHandTargetRotationCS() const { return UltrasoundHandTargetRotationCS; }

    UFUNCTION(BlueprintPure, Category = "EMR|Ultrasound")
    FVector GetUltrasoundElbowTargetLocationCS() const { return UltrasoundElbowTargetLocationCS; }

    void SetUltrasoundHandTarget(const FVector& WorldLocation, const FRotator& WorldRotation);
    void ClearUltrasoundHandTarget();

    UFUNCTION()
    void OnRep_IsSeated();

protected:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Collision")
    float FixedCapsuleRadius = 42.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Collision")
    float FixedCapsuleHalfHeight = 96.f;

private:
    void RefreshSeatedRenderState();
    UPROPERTY(VisibleAnywhere, Category = "EMR|Essential Variables")
    TWeakObjectPtr<APlayerController> CachedPlayerController;
	

    UPROPERTY(ReplicatedUsing = "OnRep_IsSeated", VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
        bool bIsSeated = false;

    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
    FGameplayTag SeatedAnimationTag;

        bool bSeatedRotateBodyWithCamera = false;
        bool bSavedUseControllerRotationYaw = false;
        bool bHasSavedSeatedRotation = false;



	UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
	TObjectPtr<UEMRInteractableDetectionComponent> InteractableDetectionComponent = nullptr;

	UFUNCTION()
	void HandleInteractableTargetChanged(AActor* NewTarget);

	TWeakObjectPtr<AActor> PreviousInteractableTarget;
	
	
	
	/**********************************************************************/
	/*                             Camera                                 */
	/**********************************************************************/



private:

    UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
    TObjectPtr<USpringArmComponent> CameraBoom = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
    TObjectPtr<UCameraComponent> Camera = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
	TObjectPtr<USceneComponent> LookTarget = nullptr;
	
    UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
    FComponentReference PlayerMeshComponent;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
	FComponentReference SeatedCameraMesh;



	UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
	FName SeatedCameraSocketName = TEXT("headSocket");

	UPROPERTY(EditDefaultsOnly, Category = "EMR|View", meta = (ClampMin = "0.0", UIMin = "0.0", UIMax = "2.0"))
	float SeatedCameraBlendDuration = 0.25f;

	UPROPERTY()
	FTransform DefaultCameraBoomRelativeTransform;

	UPROPERTY()
	FTransform CameraTransitionStartWorld;

	UPROPERTY()
	FTransform CameraTransitionTargetWorld;

	UPROPERTY()
	float CameraTransitionElapsed = 0.f;

	UPROPERTY()
	bool bCameraTransitionActive = false;

	UPROPERTY()
	bool bCameraTransitionToSeated = false;

    UPROPERTY()
    bool bCameraAttachedToSeat = false;

    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "EMR|View", meta = (AllowPrivateAccess = "true"))
    FVector LookTargetLocation = FVector::ZeroVector;

    USkeletalMeshComponent* ResolveSeatedCameraMesh() const;
    USkeletalMeshComponent* ResolvePlayerMeshComponent() const;
    bool CanUseSeatedCameraSocket(const USkeletalMeshComponent* InMesh) const;
    void HandleSeatedCameraStateChanged();
    void UpdateLookTargetLocation(bool bForceReplication);
    void UpdateTickState();
	void StartCameraTransition(bool bToSeated);
	void UpdateCameraTransition(float DeltaSeconds);
	void FinishCameraTransition();
	FTransform GetDefaultCameraBoomWorldTransform() const;
	void CacheDefaultCameraBoomTransform();

	/**********************************************************************/
	/*                           Hub Tablet                               */
	/**********************************************************************/

	UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Tablet")
	TObjectPtr<UChildActorComponent> HubTabletComponent = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Tablet")
	TSubclassOf<AEMRHubTabletActor> HubTabletClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Hub|Tablet")
	FName HubTabletSocketName = TEXT("hand_rSocket");

	UPROPERTY(VisibleAnywhere, Category = "EMR|Hub|Tablet")
	TObjectPtr<UWidgetInteractionComponent> WorldWidgetInteraction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Interaction|Widgets")
	float WorldWidgetInteractionDistance = 900.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Interaction|Widgets")
	TEnumAsByte<ECollisionChannel> WorldWidgetInteractionTraceChannel = ECC_InteractableWidgets;

	
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Carry|FirstPerson")
    TObjectPtr<UStaticMeshComponent> FirstPersonCarriedItemMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Carry|FirstPerson")
	TObjectPtr<UWidgetComponent> FirstPersonCarriedItemWidget = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	TObjectPtr<USkeletalMeshComponent> FirstPersonWatchProxyMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	TObjectPtr<UWidgetComponent> FirstPersonWatchWidget = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	TObjectPtr<UStaticMeshComponent> FirstPersonWatchMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	FTransform FirstPersonWatchProxyTransform = FTransform::Identity;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	TSubclassOf<UUserWidget> FirstPersonWatchWidgetClass = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	FTransform FirstPersonWatchWidgetTransform = FTransform::Identity;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	FName WatchWidgetSocketName = NAME_None;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	FName FirstPersonWatchMeshSocketName = NAME_None;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	FTransform FirstPersonWatchMeshTransform = FTransform::Identity;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	bool bCopyThirdPersonWatchMeshToProxy = true;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	TArray<FName> WatchProxyHiddenBones;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|FirstPerson")
	TArray<FName> WatchProxyVisibleBoneRoots;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
	TObjectPtr<UStaticMeshComponent> ThirdPersonWatchMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
	FName ThirdPersonWatchSocketName = NAME_None;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|ThirdPerson")
	FTransform ThirdPersonWatchMeshTransform = FTransform::Identity;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|Debug")
	bool bWatchProxyDebugLogs = false;


	UPROPERTY(VisibleAnywhere, Category = "EMR|Placement")
	TObjectPtr<UEMRItemPlacementComponent> ItemPlacementComponent = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Placement|Preview")
	TObjectPtr<UStaticMeshComponent> PlacementPreviewMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Placement|Preview")
	TObjectPtr<UMaterialInterface> PlacementPreviewMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Placement|Preview")
	FName PlacementPreviewColorParam = TEXT("TintColor");

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Placement|Preview")
	FLinearColor PlacementPreviewValidColor = FLinearColor(0.f, 1.f, 0.f, 0.35f);

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Placement|Preview")
	FLinearColor PlacementPreviewInvalidColor = FLinearColor(1.f, 0.f, 0.f, 0.35f);

    UPROPERTY(EditAnywhere, Category="Camera", meta=(ClampMin="0.1", ClampMax="5.0", UIMin="0.1", UIMax="5.0"))
    float LookSensitivity = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Carry|FirstPerson", meta = (ClampMin = "0.05"))
    float FirstPersonCarriedItemRefreshInterval = 0.15f;

	/**********************************************************************/
	/*                             Inputs                                 */
	/**********************************************************************/

	
private:
void AddGameplayMappingContext() const;
    void HandleLookInput(const FInputActionValue& InputActionValue);
    void HandleMoveInput(const FInputActionValue& InputActionValue);
    void HandleToggleGameMenuInput(const FInputActionValue& InputActionValue);
    void HandleAbilityInput(EAbilityInputID AbilityInputID);
    void HandleXRayMoveLeftStarted(const FInputActionValue& InputActionValue);
    void HandleXRayMoveLeftCompleted(const FInputActionValue& InputActionValue);
    void HandleXRayMoveRightStarted(const FInputActionValue& InputActionValue);
    void HandleXRayMoveRightCompleted(const FInputActionValue& InputActionValue);
    void HandleXRayMoveForwardStarted(const FInputActionValue& InputActionValue);
    void HandleXRayMoveForwardCompleted(const FInputActionValue& InputActionValue);
    void HandleXRayMoveBackwardStarted(const FInputActionValue& InputActionValue);
    void HandleXRayMoveBackwardCompleted(const FInputActionValue& InputActionValue);
    void UpdateXRayMoveAxis();
    void ResetXRayMoveInput();
    void HandleUltrasoundMoveLeftStarted(const FInputActionValue& InputActionValue);
    void HandleUltrasoundMoveLeftCompleted(const FInputActionValue& InputActionValue);
    void HandleUltrasoundMoveRightStarted(const FInputActionValue& InputActionValue);
    void HandleUltrasoundMoveRightCompleted(const FInputActionValue& InputActionValue);
    void HandleUltrasoundMoveForwardStarted(const FInputActionValue& InputActionValue);
    void HandleUltrasoundMoveForwardCompleted(const FInputActionValue& InputActionValue);
    void HandleUltrasoundMoveBackwardStarted(const FInputActionValue& InputActionValue);
    void HandleUltrasoundMoveBackwardCompleted(const FInputActionValue& InputActionValue);
    void UpdateUltrasoundMoveAxis();
    void ResetUltrasoundMoveInput();
    void HandleUltrasoundAdjustInputTriggered(const FInputActionValue& InputActionValue);
    void HandleUltrasoundAdjustInputCompleted(const FInputActionValue& InputActionValue);
    void ResetUltrasoundAdjustInput();
   //void LogGrantedAbilities() const;
    void SetInputEnabled(const bool bIsEnabled);

    void InitializeFirstPersonCarriedItemMesh();
	void InitializeFirstPersonWatchProxy();
	void InitializeFirstPersonWatchMesh();
	void InitializeThirdPersonWatchMesh();
    void StartCarriedItemRefreshTimer();
    void StopCarriedItemRefreshTimer();
    void RefreshFirstPersonCarriedItem();
	void RefreshFirstPersonCarriedItemWidget(AActor* CarriedActor);
    void RefreshFirstPersonTubeDecals(AEMRLabAnalyzerTube* Tube);
    void BuildFirstPersonTubeDecals(AEMRLabAnalyzerTube* Tube);
    void ClearFirstPersonTubeDecals();
	void UpdatePlacementPreview();
	void SetPlacementPreviewVisible(bool bVisible);
    AActor* FindCarriedActor() const;

	void InitializeHubTabletComponent();
	void BindToHubTabletState();
	void UnbindFromHubTabletState();
	void UpdateHubTabletState();
	void HandleHubTabletRunPhaseChanged(EER_RunPhase NewPhase, EER_RunPhase PreviousPhase);
    void HandleHubTabletPendingTravelChanged();
    void HandleHubTabletSelectionCommittedChanged();
    bool TryHandleWorldWidgetClick(EAbilityInputID AbilityInputID);
    bool HasWorldWidgetUnderCrosshair(FHitResult& OutHit) const;
    bool TryHandleReceptionCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleXRayCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleUltrasoundCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleCTScanCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleIVStandCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleOxygenMachineCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleLabAnalyzerCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleUltrasoundSliderSelect(EAbilityInputID AbilityInputID);
    bool TryHandleCTScanButtonSelect(EAbilityInputID AbilityInputID);
    bool TryHandleIVStandConfirm(EAbilityInputID AbilityInputID);
    bool TryHandleOxygenMaskCancelInput(EAbilityInputID AbilityInputID);
    bool TryHandleItemDispenserButtonSelect(EAbilityInputID AbilityInputID);
    bool TryHandleLabAnalyzerButtonSelect(EAbilityInputID AbilityInputID);
    bool FindBestItemHit(const FVector& ViewLocation, const FVector& ViewDirection, FHitResult& OutBestHit) const;
    bool FindBestUsableTargetHit(const FVector& ViewLocation, const FVector& ViewDirection, const AActor* CarriedActor, FHitResult& OutBestHit) const;
    bool IsItemActor(const AActor* Actor) const;
	AEMRReceptionMachine* FindSeatedReceptionMachine() const;
    AEMRHubTabletActor* ResolveOwnedHubTablet() const;
	void UpdateHubRotationBehavior(const AEMRNightShiftGameState* RunGS);
	bool CanUseWatch() const;
	void ToggleWatchView();
	void SetWatchViewEnabled(bool bEnabled);
	void UpdateWatchAvailability(const AEMRNightShiftGameState* RunGS);
	void HandleWatchOvertimeStarted();
	void PlayWatchOvertimeCue();

	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputMappingContext> GameplayInputMappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> JumpInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> LookInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> MoveInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> ToggleGameMenuInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> XRayMoveLeftInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> XRayMoveRightInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> XRayMoveForwardInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> XRayMoveBackwardInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> UltrasoundMoveLeftInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> UltrasoundMoveRightInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> UltrasoundMoveForwardInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> UltrasoundMoveBackwardInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> UltrasoundSliderAdjustInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TMap<EAbilityInputID, TObjectPtr<const UInputAction>> GameplayAbilityInputActions;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRXRayMachine> ActiveXRayMachine;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> ActiveXRayInputMappingContext = nullptr;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRUltrasoundMachine> ActiveUltrasoundMachine;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> ActiveUltrasoundInputMappingContext = nullptr;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRCTScanMachine> ActiveCTScanMachine;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> ActiveCTScanInputMappingContext = nullptr;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRIntravenousMedicationStand> ActiveIVStand;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> ActiveIVInputMappingContext = nullptr;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMROxygenMachine> ActiveOxygenMachine;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRLabAnalyzerMachine> ActiveLabAnalyzerMachine;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> ActiveLabAnalyzerInputMappingContext = nullptr;



    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|IK")
    FName UltrasoundElbowTargetSocketName = NAME_None;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
    bool bUltrasoundExamActive = false;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FVector UltrasoundHandTargetLocation = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FRotator UltrasoundHandTargetRotation = FRotator::ZeroRotator;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FVector UltrasoundHandTargetLocationCS = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FRotator UltrasoundHandTargetRotationCS = FRotator::ZeroRotator;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|State")
    FVector UltrasoundElbowTargetLocationCS = FVector::ZeroVector;


    bool bXRayMoveLeft = false;
    bool bXRayMoveRight = false;
    bool bXRayMoveForward = false;
    bool bXRayMoveBackward = false;
    FVector2D XRayMoveAxis = FVector2D::ZeroVector;

    bool bUltrasoundMoveLeft = false;
    bool bUltrasoundMoveRight = false;
    bool bUltrasoundMoveForward = false;
    bool bUltrasoundMoveBackward = false;
    FVector2D UltrasoundMoveAxis = FVector2D::ZeroVector;

    float UltrasoundSliderAdjustAxis = 0.0f;

    UPROPERTY()
    FTimerHandle CarriedItemRefreshHandle;

    UPROPERTY()
    TWeakObjectPtr<AActor> CachedCarriedActor;

	UPROPERTY()
	TWeakObjectPtr<AActor> CachedFirstPersonWidgetActor;


    UPROPERTY(Transient)
    TArray<TObjectPtr<UDecalComponent>> FirstPersonTubeDecals;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> FirstPersonTubeDecalMIDs;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRLabAnalyzerTube> CachedPreviewTube;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PlacementPreviewMID = nullptr;

	bool bPlacementPreviewActive = false;
	bool bIsWatchViewActive = false;
	bool bHasWarnedMissingWatchMesh = false;
	bool bHasWarnedMissingThirdPersonWatchMesh = false;
	bool bHasWarnedMissingFirstPersonWatchMesh = false;
	bool bHasWarnedMissingWatchSocket = false;
	bool bHasWarnedMissingThirdPersonWatchSocket = false;

	UPROPERTY()
	FTimerHandle HubTabletBindRetryHandle;

	FDelegateHandle HubTabletRunPhaseHandle;
	FDelegateHandle HubTabletPendingTravelHandle;
	FDelegateHandle HubTabletSelectionCommittedHandle;
	FDelegateHandle WatchOvertimeHandle;

	mutable TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;

	

	/**********************************************************************/
	/*                           GAMEPLAY ABILITY                         */
	/**********************************************************************/
	
public:
	void GrantStartupAbilities();

private:
	UPROPERTY()
	mutable TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;
	
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	TArray<TSubclassOf<UGameplayAbility>> PassiveAbilities;
};
