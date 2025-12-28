#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "DEPRECATEDEMRHubNightShiftEntryWidget.generated.h"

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
class LOD_API UDEPRECATEDEMRHubNightShiftEntryWidget : public UUserWidget, public IUserObjectListEntry
{
    GENERATED_BODY()

public:
    virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

    bool IsUnlocked() const { return bIsUnlocked; }

protected:
    UPROPERTY(meta = (BindWidget))
    UTextBlock* Text_NightShiftName = nullptr;

private:
    UPROPERTY()
    TObjectPtr<UEMRNightShiftDefinition> BoundDefinition = nullptr;

    UPROPERTY()
    bool bIsUnlocked = false;
};
