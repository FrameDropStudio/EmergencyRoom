
#include "Widgets/Machine/XRay/EMRXRayPieceWidget.h"
#include "Widgets/Machine/XRay/EMRXRayMachineSpecificWidget.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Blueprint/WidgetLayoutLibrary.h"


void UEMRXRayPieceWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (Button_Piece)
    {
        Button_Piece->OnClicked.AddDynamic(this, &UEMRXRayPieceWidget::OnPieceButtonClicked);
        Button_Piece->SetBackgroundColor(FLinearColor::Transparent);
    }

    UpdateVisualFeedback();
}


void UEMRXRayPieceWidget::NativeDestruct()
{
    if (Button_Piece)
    {
        Button_Piece->OnClicked.RemoveDynamic(this, &UEMRXRayPieceWidget::OnPieceButtonClicked);
    }

    Super::NativeDestruct();
}


void UEMRXRayPieceWidget::InitializePiece(const FEMRXRayPieceData& InPieceData)
{
    PieceID = InPieceData.PieceID;
    CorrectPosition = InPieceData.CorrectPosition;
    CurrentPosition = InPieceData.CurrentPosition;
    bCorrectlyPlaced = InPieceData.bCorrectlyPlaced;

    if (Image_Piece && InPieceData.PieceTexture)
    {
        Image_Piece->SetBrushFromTexture(InPieceData.PieceTexture);
    }

    UpdateVisualFeedback();

    UE_LOG(LogTemp, Log, TEXT("[XRayPiece] Initialized piece %d at position (%.2f, %.2f)"),
        PieceID, CurrentPosition.X, CurrentPosition.Y);
}


void UEMRXRayPieceWidget::SetCurrentPosition(FVector2D NewPosition)
{
    CurrentPosition = NewPosition;
}


void UEMRXRayPieceWidget::SetCorrectlyPlaced(bool bCorrect)
{
    bCorrectlyPlaced = bCorrect;
    UpdateVisualFeedback();
}


void UEMRXRayPieceWidget::UpdateVisualFeedback()
{
    if (!Image_Piece)
    {
        return;
    }

    FLinearColor TargetColor;

    if (bDragging)
    {
        TargetColor = DraggingColor;
    }
    else if (bCorrectlyPlaced)
    {
        TargetColor = CorrectColor;
    }
    else
    {
        TargetColor = NormalColor;
    }

    Image_Piece->SetColorAndOpacity(TargetColor);
}


void UEMRXRayPieceWidget::StartDragging()
{
    if (bDragging)
    {
        return;
    }

    bDragging = true;
    UpdateVisualFeedback();

    OnPiecePickedUp.Broadcast(this);

    UE_LOG(LogTemp, Log, TEXT("[XRayPiece] Started dragging piece %d"), PieceID);
}


void UEMRXRayPieceWidget::StopDragging()
{
    if (!bDragging)
    {
        return;
    }

    bDragging = false;
    UpdateVisualFeedback();

    OnPieceDropped.Broadcast(this, CurrentPosition);

    UE_LOG(LogTemp, Log, TEXT("[XRayPiece] Stopped dragging piece %d at (%.2f, %.2f)"),
        PieceID, CurrentPosition.X, CurrentPosition.Y);
}


FReply UEMRXRayPieceWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        FVector2D LocalMousePosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
        DragOffset = LocalMousePosition;

        StartDragging();

        return FReply::Handled().DetectDrag(TakeWidget(), EKeys::LeftMouseButton);
    }

    return FReply::Unhandled();
}


FReply UEMRXRayPieceWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && bDragging)
    {
        StopDragging();
        return FReply::Handled();
    }

    return FReply::Unhandled();
}


FReply UEMRXRayPieceWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (bDragging)
    {
        FVector2D ScreenSpacePosition = InMouseEvent.GetScreenSpacePosition();
        FVector2D ViewportPosition = UWidgetLayoutLibrary::GetViewportWidgetGeometry(this).AbsoluteToLocal(ScreenSpacePosition);

        CurrentPosition = ViewportPosition - DragOffset;

        SetPositionInViewport(CurrentPosition);

        return FReply::Handled();
    }

    return FReply::Unhandled();
}


void UEMRXRayPieceWidget::OnPieceButtonClicked()
{
    UE_LOG(LogTemp, Log, TEXT("[XRayPiece] Piece %d button clicked"), PieceID);
}