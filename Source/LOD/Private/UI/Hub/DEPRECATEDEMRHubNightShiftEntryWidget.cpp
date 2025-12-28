#include "UI/Hub/DEPRECATEDEMRHubNightShiftEntryWidget.h"

#include "Components/TextBlock.h"
#include "Data/EMRNightShiftDefinition.h"

void UDEPRECATEDEMRHubNightShiftEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
    IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

    UEMRHubNightShiftEntryObject* EntryObject = Cast<UEMRHubNightShiftEntryObject>(ListItemObject);
    if (!EntryObject)
    {
        return;
    }

    BoundDefinition = EntryObject->Definition;
    bIsUnlocked = EntryObject->bUnlocked;

    if (Text_NightShiftName)
    {
        const FText NameToShow = BoundDefinition && !BoundDefinition->DisplayName.IsEmpty()
            ? BoundDefinition->DisplayName
            : FText::FromString(TEXT("Night Shift"));

        Text_NightShiftName->SetText(NameToShow);
    }
}
