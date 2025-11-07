
#pragma once

#include "CoreMinimal.h"
#include "Inventory/EMRInventoryItem.h"
#include "Widgets/EMRItemWidget.h"
#include "EMRInventoryItemSlotWidget.generated.h"



class UTextBlock;
class UEMRInventoryItem;
class UEMRInventoryItemSlotWidget;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnInventoryItemDropped, UEMRInventoryItemSlotWidget* /* Destination Widget */, UEMRInventoryItemSlotWidget* /* Source Widget */)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnButtonClick, const FInventoryItemHandle& /* ItemHandle */)

UCLASS()
class LOD_API UEMRInventoryItemSlotWidget : public UEMRItemWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

	virtual void LeftButtonClicked() override;
	virtual void RightButtonClicked() override;

	FOnInventoryItemDropped OnInventoryItemDropped;
	FOnButtonClick OnLeftButtonClicked;
	FOnButtonClick OnRightButtonClicked;
	
	void UpdateInventoryItem(const UEMRInventoryItem* NewItem);
	
	bool IsSlotEmpty() const;
	void EmptySlot();

	void SetSlotNumber(const int32 NewSlotNumber);
	int32 GetSlotNumber() const { return SlotNumber; }

	UTexture2D* GetIconTexture() const;
	void UpdateStackCount();

	const UEMRInventoryItem* GetInventoryItem() const { return InventoryItem; }
	FInventoryItemHandle GetInventoryItemHandle() const;

private:
	UPROPERTY()
	TObjectPtr<UEMRInventoryItem> InventoryItem = nullptr;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_StackCount = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_ManaCost = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_CooldownCounter = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_CooldownDuration = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Visual")
	TObjectPtr<UTexture2D> EmptyTexture = nullptr;

	int32 SlotNumber = 0;

	/************************************************/
	/*                   DRAG & DROP                */
	/************************************************/

private:
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|DragDrop")
	TSubclassOf<UDragDropOperation> DragDropOperationClass;

	/************************************************/
	/*                       GAS                    */
	/************************************************/

public:
	void StartCooldown(float TimeRemaining, float CooldownDuration);
	
	virtual void SetItemIconTexture(UTexture2D* ItemIconTexture) override;
	
private:
	void UpdateCanCastDisplay(const bool bCanCast);

	void BindCanCastGrantedAbilityDelegate();
	void UnbindCanCastGrantedAbilityDelegate();
	
	void CooldownFinished();
	void UpdateCooldown();
	void ClearCooldown();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Cooldown")
	FName IconMaterialParamName = TEXT("Icon");

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Cooldown")
	FName CooldownPercentParamName = TEXT("CooldownPercent");
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Cooldown")
	FName CanCastAbilityParamName = TEXT("CanCastAbility");

	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Cooldown")
	float CooldownUpdateFrequency = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Cooldown")
	bool bIsCooldownTwoDigit = true;
	
	FTimerHandle CooldownDurationTimerHandle;
	FTimerHandle CooldownUpdateTimerHandle;
	
	float CachedCooldownTimeRemaining = 0.f;
	float CachedCooldownDuration = 0.f;


	FNumberFormattingOptions WholeNumberFormattingOptions;
	FNumberFormattingOptions TwoDigitNumberFormattingOptions;
};
