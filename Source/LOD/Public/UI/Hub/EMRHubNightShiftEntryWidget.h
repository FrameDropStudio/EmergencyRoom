#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "EMRHubNightShiftEntryWidget.generated.h"

class UTextBlock;
class UEMRNightShiftDefinition;

UCLASS()
class LOD_API UEMRHubNightShiftEntryObject : public UObject
{
    GENERATED_BODY()

public:
    void Init(UEMRNightShiftDefinition* InDefinition, bool bInUnlocked, int32 InOfferIndex)
    {
        Definition = InDefinition;
        bUnlocked = bInUnlocked;
        OfferIndex = InOfferIndex;
    }

    UPROPERTY()
    TObjectPtr<UEMRNightShiftDefinition> Definition = nullptr;

    UPROPERTY()
    bool bUnlocked = false;

    UPROPERTY()
    int32 OfferIndex = INDEX_NONE;
};

UCLASS()
class LOD_API UEMRHubNightShiftEntryWidget : public UUserWidget, public IUserObjectListEntry
{
    GENERATED_BODY()

public:
    virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

    bool IsUnlocked() const { return bIsUnlocked; }

protected:
    UPROPERTY(meta = (BindWidget))
    UTextBlock* Text_NightShiftName = nullptr;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* Text_Status = nullptr;

private:
    UPROPERTY()
    TObjectPtr<UEMRNightShiftDefinition> BoundDefinition = nullptr;

    UPROPERTY()
    bool bIsUnlocked = false;
};
