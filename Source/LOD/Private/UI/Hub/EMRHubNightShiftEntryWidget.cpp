#include "UI/Hub/EMRHubNightShiftEntryWidget.h"

#include "Components/TextBlock.h"
#include "Data/EMRNightShiftDefinition.h"

void UEMRHubNightShiftEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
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

    if (Text_Status)
    {
        Text_Status->SetText(bIsUnlocked ? FText::FromString(TEXT("Déverrouillé")) : FText::FromString(TEXT("Verrouillé")));
    }
}
