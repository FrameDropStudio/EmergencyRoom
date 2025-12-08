#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "GameFramework/Actor.h"
#include "EMRItemBox.generated.h"

class UEMRCarryableComponent;
class UEMRInteractableComponent;
class AEMRShopItemActor;
class ACharacter;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UStaticMesh;

USTRUCT(BlueprintType)
struct FItemBoxVisual
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|ItemBox")
    FGameplayTag ItemTypeTag;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|ItemBox")
    TObjectPtr<UStaticMesh> Mesh = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|ItemBox", meta = (ClampMin = 1))
    int32 CapacityOverride = 0;
};

/**
 * Container that groups multiple clinic items under a single interactable box.
 * Supports carrying the box itself and extracting individual items on demand.
 */
UCLASS()
class LOD_API AEMRItemBox : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMRItemBox();

    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;
    virtual FLinearColor GetInteractableHighlightColor_Implementation() const override;

    /** Assign the gameplay tag describing the content type (e.g., oral meds, splints). */
    UFUNCTION(BlueprintCallable, Category = "EMR|ItemBox")
    void SetItemType(const FGameplayTag& InItemType);

    /** Update capacity for this box instance (authority only). */
    UFUNCTION(BlueprintCallable, Category = "EMR|ItemBox")
    void SetMaxCapacity(int32 InMaxCapacity);

    /** Add an item to the box; returns false if at capacity or on non-authority. */
    UFUNCTION(BlueprintCallable, Category = "EMR|ItemBox")
    bool AddItem(AEMRShopItemActor* ItemActor);

    /** Extract the most recently inserted item and drop it near the box. */
    UFUNCTION(BlueprintCallable, Category = "EMR|ItemBox")
    void ExtractItem(AActor* RequestingActor, AEMRShopItemActor* RequestingItem);

    /** Attach the box to the carrier's hand via the carryable component. */
    UFUNCTION(BlueprintCallable, Category = "EMR|ItemBox")
    bool Pickup(USkeletalMeshComponent* HandMesh);

    /** DropAtLocation the box at a target location, re-enabling collision and physics. */
    UFUNCTION(BlueprintCallable, Category = "EMR|ItemBox")
    void DropAtLocation(const FVector& TargetLocation);

    UFUNCTION(BlueprintPure, Category = "EMR|ItemBox")
    int32 GetContainedCount() const { return ContainedCount; }

    UFUNCTION(BlueprintPure, Category = "EMR|ItemBox")
    int32 GetMaxCapacity() const { return MaxCapacity; }

	UFUNCTION(BlueprintPure, Category = "EMR|ItemBox")
	AEMRShopItemActor* GetFirstItemInBox();

    UFUNCTION(BlueprintPure, Category = "EMR|ItemBox")
    const FGameplayTag& GetItemType() const { return ItemType; }

    UFUNCTION(BlueprintPure, Category = "EMR|ItemBox")
    UEMRCarryableComponent* GetCarryableComponent() const { return CarryableComponent; }

	FName GetHandSocketName() const { return HandSocketName; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Components")
    TObjectPtr<UStaticMeshComponent> BoxMesh = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Components")
    TObjectPtr<UEMRInteractableComponent> InteractableComponent = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Components")
    TObjectPtr<UEMRCarryableComponent> CarryableComponent = nullptr;

    UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_ItemType, BlueprintReadOnly, Category = "EMR|ItemBox")
    FGameplayTag ItemType;

    UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_ContainedCount, BlueprintReadOnly, Category = "EMR|ItemBox")
    int32 ContainedCount = 0;

    UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "EMR|ItemBox", meta = (ClampMin = 1))
    int32 MaxCapacity = 4;

    /** Optional visual overrides per item type (mesh and capacity). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|ItemBox")
    TArray<FItemBoxVisual> ItemTypeVisuals;



    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|ItemBox")
    FName HandSocketName = TEXT("hand_rSocket");


private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<AEMRShopItemActor>> ContainedItems;

    UFUNCTION()
    void OnRep_ItemType();

    UFUNCTION()
    void OnRep_ContainedCount();

    void ApplyVisualForItemType();
};
