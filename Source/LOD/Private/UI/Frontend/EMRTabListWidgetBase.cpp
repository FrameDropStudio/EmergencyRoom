


#include "UI/Frontend/EMRTabListWidgetBase.h"

#include "Editor/WidgetCompilerLog.h"
#include "UI/Frontend/EMRCommonButtonBase.h"



void UEMRTabListWidgetBase::RequestRegisterTab(const FName& InTabID, const FText& InTabDisplayName)
{
	
}


#if WITH_EDITOR
void UEMRTabListWidgetBase::ValidateCompiledDefaults(class IWidgetCompilerLog& CompileLog) const
{
	Super::ValidateCompiledDefaults(CompileLog);

	if (!TabButtonEntryWidgetClass)
	{
		CompileLog.Error(FText::FromString(TEXT("The variable TabButtonEntryWidgetClass has no valid entry specified. ") +
			GetClass()->GetName() + TEXT(" needs a valid entry widget class to function properly.")));
	}
}
#endif
