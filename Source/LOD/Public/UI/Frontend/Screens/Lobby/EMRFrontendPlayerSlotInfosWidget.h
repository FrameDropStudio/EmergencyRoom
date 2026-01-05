#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMRFrontendPlayerSlotInfosWidget.generated.h"

class UCommonTextBlock;

UCLASS()
class LOD_API UEMRFrontendPlayerSlotInfosWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Lobby")
    void SetPlayerInfo(const FText& PlayerName, bool bIsReady);

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    void ClearPlayerInfo();

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_PlayerName;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCommonTextBlock> CommonTextBlock_ReadyStatus;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby")
    FText ReadyText;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby")
    FText NotReadyText;
};
