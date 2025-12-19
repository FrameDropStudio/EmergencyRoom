


#include "UI/Frontend/EMROptionsScreenWidget.h"

#include "ICommonInputModule.h"
#include "Input/CommonUIInputTypes.h"
#include "UI/Frontend/DebugHelper.h"
#include "UI/Frontend/EMRListDataObjectCollection.h"
#include "UI/Frontend/EMROptionsDataRegistry.h"
#include "UI/Frontend/EMRPlayScreenWidget.h"
#include "UI/Frontend/EMRTabListWidgetBase.h"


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

	TabListWidget_OptionsTabs->OnTabSelected.AddUniqueDynamic(this, &ThisClass::OnOptionsTabSelected);
}


void UEMROptionsScreenWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	for (UEMRListDataObjectCollection* TabCollection : GetOrCreateDataRegistry()->GetRegisteredOptionsTabCollections())
	{
		if (!TabCollection) continue;

		const FName TabID = TabCollection->GetDataID();

		// if there is already a tab button with this ID, skip it.
		if (TabListWidget_OptionsTabs->GetTabButtonBaseByID(TabID) != nullptr)
		{
			continue;
		}

		TabListWidget_OptionsTabs->RequestRegisterTab(TabID, TabCollection->GetDataDisplayName());
	}
}


UEMROptionsDataRegistry* UEMROptionsScreenWidget::GetOrCreateDataRegistry()
{
	if (!CreatedOwningDataRegistry)
	{
		CreatedOwningDataRegistry = NewObject<UEMROptionsDataRegistry>();
		CreatedOwningDataRegistry->InitOptionsDataRegistry(GetOwningLocalPlayer());
	}

	checkf(CreatedOwningDataRegistry, TEXT("Data registry for Options screen is not valid"))

	return CreatedOwningDataRegistry;
}


void UEMROptionsScreenWidget::OnResetBoundActionTriggered()
{
	Debug::Print(TEXT("Reset bound action triggered"));
}


void UEMROptionsScreenWidget::OnBackBoundActionTriggered()
{
	DeactivateWidget();
}


void UEMROptionsScreenWidget::OnOptionsTabSelected(FName TabID)
{
	Debug::Print(TEXT("New tab selected, Tab ID: ") + TabID.ToString());
}
