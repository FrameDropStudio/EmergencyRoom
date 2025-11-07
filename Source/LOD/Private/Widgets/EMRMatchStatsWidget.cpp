

#include "EMRMatchStatsWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Framework/EMRDestroyer.h"
#include "GAS/Abilities/EMRGameplayTypes.h"
#include "Kismet/GameplayStatics.h"


void UEMRMatchStatsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	Destroyer = Cast<AEMRDestroyer>(UGameplayStatics::GetActorOfClass(this, AEMRDestroyer::StaticClass()));

	if (Destroyer)
	{
		Destroyer->OnTeamUnitCountUpdated.AddUObject(this, &ThisClass::UpdateTeamDominance);
		Destroyer->OnGoalReached.AddUObject(this, &ThisClass::MatchFinished);
		if (GetWorld())
		{
			GetWorld()->GetTimerManager().SetTimer(UpdateDestroyerProgressTimerHandle, this, &ThisClass::UpdateDestroyerProgress, DestroyerProgressUpdateFrequency, true);
		}
	}
}


void UEMRMatchStatsWidget::UpdateTeamDominance(const int32 TeamOneCount, const int32 TeamTwoCount)
{
	if (!Text_TeamOneCount || !Text_TeamTwoCount) { return; }

	Text_TeamOneCount->SetText(FText::AsNumber(TeamOneCount));
	Text_TeamTwoCount->SetText(FText::AsNumber(TeamTwoCount));
}


void UEMRMatchStatsWidget::MatchFinished(AActor* ViewTarget, EEMRTeam WinningTeam)
{
	if (!ViewTarget || !GetWorld() || !Image_DestroyerProgress) { return; }

	const float DestroyerProgress = (WinningTeam == EEMRTeam::TeamOne) ?  0.f : 1.f;
	GetWorld()->GetTimerManager().ClearTimer(UpdateDestroyerProgressTimerHandle);
	Image_DestroyerProgress->GetDynamicMaterial()->SetScalarParameterValue(DestroyerProgressDynamicMaterialParamName, DestroyerProgress);
}


void UEMRMatchStatsWidget::UpdateDestroyerProgress()
{
	if (Destroyer && Image_DestroyerProgress)
	{
		const float DestroyerProgress = Destroyer->GetDestroyerProgress();
		Image_DestroyerProgress->GetDynamicMaterial()->SetScalarParameterValue(DestroyerProgressDynamicMaterialParamName, DestroyerProgress);
	}
}
