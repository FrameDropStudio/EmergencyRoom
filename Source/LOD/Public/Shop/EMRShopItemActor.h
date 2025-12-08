
#pragma once


#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "EMRShopItemActor.generated.h"

class UCapsuleComponent;
class UEMRShopItemData;
class UEMRInteractableComponent;
class UEMRCarryableComponent;

/**
 * World representation of a clinic item that can be picked up / dropped.
 */
UCLASS()
class LOD_API AEMRShopItemActor : public AActor, public IEMRInteractableInterface
{
        GENERATED_BODY()

public:
    AEMRShopItemActor();

    virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;
    virtual FLinearColor GetInteractableHighlightColor_Implementation() const override;

    UFUNCTION(BlueprintCallable, Category = "EMR|Item")
    void SetItemData(const UEMRShopItemData* InItemData);

    UFUNCTION(BlueprintCallable, Category = "EMR|Item")
    void SetQuantity(const int32 NewQuantity);

    UFUNCTION(BlueprintCallable, Category = "EMR|Item")
    void SetDurability(const float NewDurability);

    UFUNCTION(BlueprintCallable, Category = "EMR|Item")
    void SetItemOwner(AActor* NewOwner);

    UFUNCTION()
    void OnRep_ItemData();

    UFUNCTION(BlueprintCallable, Category = "EMR|Item")
    bool Pickup(USkeletalMeshComponent* HandMesh);

    UFUNCTION(BlueprintCallable, Category = "EMR|Item")
    void DropAtLocation(const FVector& TargetLocation);

    UFUNCTION(BlueprintPure, Category = "EMR|Item")
    const UEMRShopItemData* GetItemData() const { return ItemData; }

    UFUNCTION(BlueprintPure, Category = "EMR|Item")
    int32 GetStackQuantity() const { return Quantity; }

    UFUNCTION(BlueprintPure, Category = "EMR|Item")
    float GetDurability() const { return Durability; }

    UFUNCTION(BlueprintPure, Category = "EMR|Item")
    UEMRCarryableComponent* GetCarryableComponent() const { return CarryableComponent; }

	UFUNCTION(BlueprintPure, Category = "EMR|Item")
	FName GetHandSocketName() const { return HandSocketName; }

protected:
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_ItemData, BlueprintReadOnly, Category = "EMR|Item", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<const UEMRShopItemData> ItemData = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Carry")
    FName HandSocketName = TEXT("hand_rSocket");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Carry")
    FTransform HandOffset;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "EMR|Item")
    TObjectPtr<AActor> ItemOwner = nullptr;

    UPROPERTY(VisibleAnywhere, Replicated, BlueprintReadOnly, Category = "EMR|Item", meta = (ClampMin = 1))
    int32 Quantity = 1;
	
    UPROPERTY(VisibleAnywhere, Replicated, BlueprintReadOnly, Category = "EMR|Item", meta = (ClampMin = 0.0f, ClampMax = 1.0f))
    float Durability = 1.0f;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
	TObjectPtr<UEMRInteractableComponent> InteractableComponent;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Carry")
    TObjectPtr<UEMRCarryableComponent> CarryableComponent;

    void ApplyItemDataToMesh();
    void ApplyItemDataToActor();
};
