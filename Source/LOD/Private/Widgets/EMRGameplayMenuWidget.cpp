

#include "EMRGameplayMenuWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/KismetSystemLibrary.h"


void UEMRGameplayMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	Button_MainMenu->OnClicked.AddDynamic(this, &ThisClass::BackToMainMenu);
	Button_QuitGame->OnClicked.AddDynamic(this, &ThisClass::QuitGame);
}


void UEMRGameplayMenuWidget::SetTitleText(const FString& NewTitle)
{
	if (!Text_MenuTitle) { return; }
	
	Text_MenuTitle->SetText(FText::FromString(NewTitle));
}


FOnButtonClickedEvent& UEMRGameplayMenuWidget::GetResumeButtonClickedEventDelegate()
{
	return Button_Resume->OnClicked;
}


void UEMRGameplayMenuWidget::BackToMainMenu()
{
	
}


void UEMRGameplayMenuWidget::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, true);
}
