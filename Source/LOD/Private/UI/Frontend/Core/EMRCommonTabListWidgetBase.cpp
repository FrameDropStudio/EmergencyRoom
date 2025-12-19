


#include "UI/Frontend/Core/EMRCommonTabListWidgetBase.h"

#include "Editor/WidgetCompilerLog.h"
#include "UI/Frontend/Core/EMRCommonButtonBase.h"
#include "UI/Frontend/Core/EMRCommonButtonBase.h"


void UEMRCommonTabListWidgetBase::RequestRegisterTab(const FName& InTabID, const FText& InTabDisplayName)
{
	RegisterTab(InTabID, TabButtonEntryWidgetClass, nullptr, -1);

	if (UEMRCommonButtonBase* FoundTabButton = Cast<UEMRCommonButtonBase>(GetTabButtonBaseByID(InTabID)))
	{
		FoundTabButton->SetButtonText(InTabDisplayName);
	}
}


#if WITH_EDITOR
void UEMRCommonTabListWidgetBase::ValidateCompiledDefaults(class IWidgetCompilerLog& CompileLog) const
{
	Super::ValidateCompiledDefaults(CompileLog);

	if (!TabButtonEntryWidgetClass)
	{
		CompileLog.Error(FText::FromString(TEXT("The variable TabButtonEntryWidgetClass has no valid entry specified. ") +
			GetClass()->GetName() + TEXT(" needs a valid entry widget class to function properly.")));
	}
}
#endif
