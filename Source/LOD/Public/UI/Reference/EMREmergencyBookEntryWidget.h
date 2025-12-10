#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "EMREmergencyBookEntryWidget.generated.h"

class UTextBlock;
class UEMREmergencyBookEntryObject;
enum class EEmergencyBookDisplayMode : uint8;

UCLASS()
class LOD_API UEMREmergencyBookEntryWidget : public UUserWidget, public IUserObjectListEntry
{
    GENERATED_BODY()

public:
    virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_PathologyName;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_Exams;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_Treatments;
};
