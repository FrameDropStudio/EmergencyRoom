#include "UI/Reference/EMREmergencyBookEntryWidget.h"

#include "Components/TextBlock.h"
#include "UI/Reference/EMREmergencyBookWidget.h"

void UEMREmergencyBookEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
    Super::NativeOnListItemObjectSet(ListItemObject);

    const UEMREmergencyBookEntryObject* EntryObject = Cast<UEMREmergencyBookEntryObject>(ListItemObject);
    if (!EntryObject)
    {
        return;
    }

    if (Text_PathologyName)
    {
        Text_PathologyName->SetText(EntryObject->Entry.PathologyName);
    }

    if (Text_Exams)
    {
        Text_Exams->SetText(EntryObject->Entry.ExamsText);
    }

    if (Text_Treatments)
    {
        Text_Treatments->SetText(EntryObject->Entry.TreatmentsText);
    }
}
