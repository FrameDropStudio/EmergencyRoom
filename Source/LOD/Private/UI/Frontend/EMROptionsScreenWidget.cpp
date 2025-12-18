


#include "UI/Frontend/EMROptionsScreenWidget.h"

#include "ICommonInputModule.h"
#include "Input/CommonUIInputTypes.h"
#include "UI/Frontend/DebugHelper.h"
#include "UI/Frontend/EMRPlayScreenWidget.h"


void UEMROptionsScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (ResetAction.IsNull()) return;
	
	ResetActionHandle = RegisterUIActionBinding(FBindUIActionArgs(ResetAction,
		true,
		FSimpleDelegate::CreateUObject(this, &ThisClass::OnResetBoundActionTriggered)));

	BackActionHandle = RegisterUIActionBinding(FBindUIActionArgs(ICommonInputModule::GetSettings().GetDefaultBackAction(),
		true,
		FSimpleDelegate::CreateUObject(this, &ThisClass::OnBackBoundActionTriggered)));
}


void UEMROptionsScreenWidget::OnResetBoundActionTriggered()
{
	Debug::Print(TEXT("Reset bound action triggered"));
}


void UEMROptionsScreenWidget::OnBackBoundActionTriggered()
{
	DeactivateWidget();
}
