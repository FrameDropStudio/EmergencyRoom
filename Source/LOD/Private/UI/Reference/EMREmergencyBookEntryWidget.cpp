#include "UI/Reference/EMREmergencyBookEntryWidget.h"

#include "Components/TextBlock.h"
#include "UI/Reference/EMREmergencyBookWidget.h"

void UEMREmergencyBookEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{

    const UEMREmergencyBookEntryObject* EntryObject = Cast<UEMREmergencyBookEntryObject>(ListItemObject);
    if (!EntryObject)
    {
        return;
    }

    if (Text_PathologyName)
    {
        Text_PathologyName->SetText(EntryObject->Entry.PathologyName);
    }

    const bool bShowExams = EntryObject->DisplayMode == EEmergencyBookDisplayMode::Exams;

    if (Text_Exams)
    {
        Text_Exams->SetText(EntryObject->Entry.ExamsText);
        Text_Exams->SetVisibility(bShowExams ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    }

    if (Text_Treatments)
    {
        Text_Treatments->SetText(EntryObject->Entry.TreatmentsText);
        Text_Treatments->SetVisibility(bShowExams ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    }
}
