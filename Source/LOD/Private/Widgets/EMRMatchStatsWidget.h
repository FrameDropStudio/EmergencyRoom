
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMRMatchStatsWidget.generated.h"


enum class EEMRTeam : uint8;
class AEMRDestroyer;
class UTextBlock;
class UImage;

UCLASS()
class LOD_API UEMRMatchStatsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

private:
	void UpdateTeamDominance(const int32 TeamOneCount, const int32 TeamTwoCount);
	void MatchFinished(AActor* ViewTarget, EEMRTeam WinningTeam);
	void UpdateDestroyerProgress();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|MatchStats")
	float DestroyerProgressUpdateFrequency = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|MatchStats")
	FName DestroyerProgressDynamicMaterialParamName = FName(TEXT("DestroyerProgress"));
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_DestroyerProgress = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_TeamOneCount = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_TeamTwoCount = nullptr;

	UPROPERTY()
	TObjectPtr<AEMRDestroyer> Destroyer = nullptr;

	FTimerHandle UpdateDestroyerProgressTimerHandle;
};
