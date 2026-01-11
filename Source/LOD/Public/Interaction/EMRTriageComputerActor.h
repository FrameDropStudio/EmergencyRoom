#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "EMRTriageComputerActor.generated.h"

class UArrowComponent;
class UEMRInteractableComponent;
class UStaticMeshComponent;
class USceneComponent;
class UUserWidget;
class UWidgetComponent;
class AEMRPlayerCharacter;
class AEMRPlayerState;
class AEMRNightShiftGameState;
struct FTimerHandle;
enum class EER_RunPhase : uint8;

UCLASS()
class LOD_API AEMRTriageComputerActor : public AActor, public IEMRInteractableInterface
{
	GENERATED_BODY()

public:
	AEMRTriageComputerActor();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "EMR|Triage")
	bool IsOccupied() const;

	UFUNCTION(BlueprintPure, Category = "EMR|Triage")
	AEMRPlayerState* GetSeatedPlayerState() const { return SeatedPlayerState; }

	UFUNCTION(BlueprintPure, Category = "EMR|Triage")
	UWidgetComponent* GetTriageWidgetComponent() const { return TriageWidgetComponent; }

	UFUNCTION(BlueprintPure, Category = "EMR|Triage")
	USceneComponent* GetSeatPointComponent() const;

	UFUNCTION(BlueprintPure, Category = "EMR|Triage")
	FTransform GetExitTransform() const;

	// IEMRInteractableInterface
	virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
	virtual FText GetInteractableDisplayName_Implementation() const override;
	virtual bool IsInteractableEnabled_Implementation() const override;

	UFUNCTION(Server, Reliable)
	void Server_RequestSeat(AEMRPlayerCharacter* PlayerCharacter);

	UFUNCTION(Server, Reliable)
	void Server_RequestUnseat(AEMRPlayerCharacter* PlayerCharacter);

protected:
	UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
	TObjectPtr<USceneComponent> Root = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
	TObjectPtr<UStaticMeshComponent> ComputerMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
	TObjectPtr<UWidgetComponent> TriageWidgetComponent = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
	TObjectPtr<UArrowComponent> SeatPoint = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Triage")
	TObjectPtr<UArrowComponent> ExitPoint = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
	TObjectPtr<UEMRInteractableComponent> InteractableComponent = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage")
	bool bOverrideTriageWidgetTransform = false;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage")
	FTransform TriageWidgetRelativeTransform = FTransform::Identity;

private:
	void InitializeWidgetComponent();
	void RefreshWidgetOwner();
	void BindWidgetExitHandler();
	void HandleExitRequested();

	void SeatPlayer(AEMRPlayerCharacter* PlayerCharacter);
	void UnseatPlayer(AEMRPlayerCharacter* PlayerCharacter);
	void UpdateInteractionState();
	void BindToRunPhase();
	void UnbindFromRunPhase();
	void HandleRunPhaseChanged(EER_RunPhase NewPhase, EER_RunPhase PreviousPhase);

	UFUNCTION()
	void OnRep_SeatedPlayerState();

	UPROPERTY(ReplicatedUsing = OnRep_SeatedPlayerState)
	TObjectPtr<AEMRPlayerState> SeatedPlayerState = nullptr;

	TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;
	FDelegateHandle RunPhaseHandle;
	FTimerHandle RunPhaseBindRetryHandle;
};
