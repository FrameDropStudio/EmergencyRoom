
#include "Widgets/Machine/XRay/EMRXRayPieceWidget.h"
#include "Widgets/Machine/XRay/EMRXRayMachineTaskWidget.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"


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
    	FSlateBrush Brush;
    	Brush.SetResourceObject(InPieceData.PieceTexture);
    	
    	Brush.SetUVRegion(FBox2D(InPieceData.UVPosition,InPieceData.UVPosition + InPieceData.UVSize));

    	const FVector2D TextureSize(InPieceData.PieceTexture->GetSizeX(), InPieceData.PieceTexture->GetSizeY());
    	const FVector2D PieceSizeInPixels = InPieceData.UVSize * TextureSize;

    	Brush.ImageSize = PieceSizeInPixels;
    	Brush.DrawAs = ESlateBrushDrawType::Image;
    	Brush.Tiling = ESlateBrushTileType::NoTile;
        
    	Image_Piece->SetBrush(Brush);

    	if (Button_Piece)
    	{
    		if (UCanvasPanelSlot* ButtonSlot = Cast<UCanvasPanelSlot>(Button_Piece->Slot))
    		{
    			ButtonSlot->SetSize(PieceSizeInPixels);
    		}
    	}
    	
    	UE_LOG(LogTemp, Warning, TEXT("[DEBUG] InitPiece %d | UV: (%.3f,%.3f) + (%.3f,%.3f) | Pos: (%.2f,%.2f)"),
		   PieceID,
		   InPieceData.UVPosition.X, InPieceData.UVPosition.Y,
		   InPieceData.UVSize.X, InPieceData.UVSize.Y,
		   CurrentPosition.X, CurrentPosition.Y);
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

	if (Border_Validation)
	{
		if (bCorrectlyPlaced)
		{
			Border_Validation->SetBrushColor(FLinearColor::Green);
		}
		else
		{
			Border_Validation->SetBrushColor(FLinearColor::Transparent);
		}
	}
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
	if (bCorrectlyPlaced)
	{
		return FReply::Handled();
	}
	
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
		{
			UCanvasPanel* ParentCanvas = Cast<UCanvasPanel>(GetParent());
			if (ParentCanvas)
			{
				FVector2D ScreenSpacePosition = InMouseEvent.GetScreenSpacePosition();
				FVector2D LocalPositionInCanvas = ParentCanvas->GetCachedGeometry().AbsoluteToLocal(ScreenSpacePosition);

				DragOffset = LocalPositionInCanvas - CanvasSlot->GetPosition();

				UE_LOG(LogTemp, Warning, TEXT("[DEBUG] MouseDown Piece %d | Canvas Pos: (%.2f,%.2f) | Mouse Canvas: (%.2f,%.2f) | Offset: (%.2f,%.2f)"),
					PieceID,
					CanvasSlot->GetPosition().X, CanvasSlot->GetPosition().Y,
					LocalPositionInCanvas.X, LocalPositionInCanvas.Y,
					DragOffset.X, DragOffset.Y);

				StartDragging();

				// ✅ Capturer la souris pour suivre en dehors du widget
				return FReply::Handled()
					.CaptureMouse(TakeWidget())
					.DetectDrag(TakeWidget(), EKeys::LeftMouseButton);
				
				return FReply::Handled().DetectDrag(TakeWidget(), EKeys::LeftMouseButton);
			}
		}
	}

    return FReply::Unhandled();
}


FReply UEMRXRayPieceWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && bDragging)
    {
        StopDragging();
    	return FReply::Handled().ReleaseMouseCapture();
        return FReply::Handled();
    }

    return FReply::Unhandled();
}


FReply UEMRXRayPieceWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging && !InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		UE_LOG(LogTemp, Warning, TEXT("[XRayPiece] Force stopping drag for piece %d (mouse button released)"), PieceID);
		StopDragging();
		return FReply::Handled().ReleaseMouseCapture();
		return FReply::Handled();
	}
	
	if (bDragging)
	{
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
		{
			UCanvasPanel* ParentCanvas = Cast<UCanvasPanel>(GetParent());
			if (ParentCanvas)
			{
				FVector2D ScreenSpacePosition = InMouseEvent.GetScreenSpacePosition();
				FVector2D LocalPositionInCanvas = ParentCanvas->GetCachedGeometry().AbsoluteToLocal(ScreenSpacePosition);
				FVector2D NewPosition = LocalPositionInCanvas - DragOffset;

				CurrentPosition = NewPosition;
				CanvasSlot->SetPosition(NewPosition);

				return FReply::Handled();
			}
		}
	}
	
    return FReply::Unhandled();
}


void UEMRXRayPieceWidget::OnPieceButtonClicked()
{
    UE_LOG(LogTemp, Log, TEXT("[XRayPiece] Piece %d button clicked"), PieceID);
}