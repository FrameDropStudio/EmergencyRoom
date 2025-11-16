#pragma once

#include "CoreMinimal.h"
#include "GameFramework/StaticMeshActor.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "Interaction/EMRClinicItemActor.generated.h"

class UEMRShopItemData;
class UEMRInteractableComponent;
class UEMRCarryableComponent;

/**
 * World representation of a clinic item that can be picked up / dropped.
 */
UCLASS()
class LOD_API AEMRClinicItemActor : public AStaticMeshActor, public IEMRInteractableInterface
{
        GENERATED_BODY()

public:
        AEMRClinicItemActor();

        virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
        virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;

        UFUNCTION(BlueprintCallable, Category = "EMR|Item")
        void SetItemData(const UEMRShopItemData* InItemData);

        UFUNCTION(BlueprintCallable, Category = "EMR|Item")
        void SetQuantity(const int32 NewQuantity);

        UFUNCTION(BlueprintCallable, Category = "EMR|Item")
        void SetDurability(const float NewDurability);

        UFUNCTION(BlueprintCallable, Category = "EMR|Item")
        void SetItemOwner(AActor* NewOwner);

        UFUNCTION(BlueprintCallable, Category = "EMR|Item")
        void Pickup(USkeletalMeshComponent* HandMesh);

        UFUNCTION(BlueprintCallable, Category = "EMR|Item")
        void Drop();

        UFUNCTION(BlueprintPure, Category = "EMR|Item")
        const UEMRShopItemData* GetItemData() const { return ItemData; }

        UFUNCTION(BlueprintPure, Category = "EMR|Item")
        int32 GetStackQuantity() const { return Quantity; }

        UFUNCTION(BlueprintPure, Category = "EMR|Item")
        float GetDurability() const { return Durability; }

protected:
        virtual void BeginPlay() override;

        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Item")
        TObjectPtr<const UEMRShopItemData> ItemData = nullptr;

        UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
        TObjectPtr<UEMRInteractableComponent> InteractableComponent;

        UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Carry")
        TObjectPtr<UEMRCarryableComponent> CarryableComponent;

        UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Carry")
        FName HandSocketName = TEXT("hand_rSocket");

        UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Carry")
        FTransform HandOffset;

        UPROPERTY(Replicated, BlueprintReadOnly, Category = "EMR|Item")
        TObjectPtr<AActor> ItemOwner = nullptr;

        UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "EMR|Item", meta = (ClampMin = 1))
        int32 Quantity = 1;

        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Item", meta = (ClampMin = 1))
        int32 MaxQuantity = 1;

        UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "EMR|Item", meta = (ClampMin = 0.0f, ClampMax = 1.0f))
        float Durability = 1.0f;

private:
};
