#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EMRXRayPieceWidget.generated.h"

class UBorder;
class UImage;
class UButton;
struct FEMRXRayPieceData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPiecePickedUp, UEMRXRayPieceWidget*, PieceWidget);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPieceDropped, UEMRXRayPieceWidget*, PieceWidget, FVector2D, DropPosition);

/**
 * Widget representing a single draggable piece of the X-Ray puzzle
 */

UCLASS()
class LOD_API UEMRXRayPieceWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "EMR|XRay|Piece")
    void InitializePiece(const FEMRXRayPieceData& InPieceData);
	
    UFUNCTION(BlueprintPure, Category = "EMR|XRay|Piece")
    int32 GetPieceID() const { return PieceID; }

    UFUNCTION(BlueprintPure, Category = "EMR|XRay|Piece")
    FVector2D GetCurrentPosition() const { return CurrentPosition; }

    UFUNCTION(BlueprintCallable, Category = "EMR|XRay|Piece")
    void SetCurrentPosition(FVector2D NewPosition);

    UFUNCTION(BlueprintPure, Category = "EMR|XRay|Piece")
    FVector2D GetCorrectPosition() const { return CorrectPosition; }

    UFUNCTION(BlueprintPure, Category = "EMR|XRay|Piece")
    bool IsCorrectlyPlaced() const { return bCorrectlyPlaced; }

    /** Mark piece as correctly/incorrectly placed */
    UFUNCTION(BlueprintCallable, Category = "EMR|XRay|Piece")
    void SetCorrectlyPlaced(bool bCorrect);

    /** Update visual feedback based on placement */
    UFUNCTION(BlueprintCallable, Category = "EMR|XRay|Piece")
    void UpdateVisualFeedback();

    UFUNCTION(BlueprintCallable, Category = "EMR|XRay|Piece")
    void StartDragging();

    UFUNCTION(BlueprintCallable, Category = "EMR|XRay|Piece")
    void StopDragging();

    UFUNCTION(BlueprintPure, Category = "EMR|XRay|Piece")
    bool IsDragging() const { return bDragging; }

	
	/** Events */
	UPROPERTY(BlueprintAssignable, Category = "EMR|XRay|Piece")
	FOnPiecePickedUp OnPiecePickedUp;

	UPROPERTY(BlueprintAssignable, Category = "EMR|XRay|Piece")
	FOnPieceDropped OnPieceDropped;

	
protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

    UFUNCTION()
    void OnPieceButtonClicked();

	
private:
    /** Piece data */
    UPROPERTY(BlueprintReadOnly, Category = "EMR|XRay|Piece", meta = (AllowPrivateAccess = "true"))
    int32 PieceID = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|XRay|Piece", meta = (AllowPrivateAccess = "true"))
    FVector2D CorrectPosition = FVector2D::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|XRay|Piece", meta = (AllowPrivateAccess = "true"))
    FVector2D CurrentPosition = FVector2D::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|XRay|Piece", meta = (AllowPrivateAccess = "true"))
    bool bCorrectlyPlaced = false;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|XRay|Piece", meta = (AllowPrivateAccess = "true"))
    bool bDragging = false;

	
    /** Offset from mouse cursor when dragging starts */
    UPROPERTY()
    FVector2D DragOffset = FVector2D::ZeroVector;

	
    /** UI Widgets */
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> Image_Piece;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Piece;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Border_Validation;
	
    /** Visual feedback colors */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Piece|Visual")
    FLinearColor NormalColor = FLinearColor::White;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Piece|Visual")
    FLinearColor CorrectColor = FLinearColor::Green;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Piece|Visual")
    FLinearColor DraggingColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.7f);
};