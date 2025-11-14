#pragma once

#include "CoreMinimal.h"
#include "Widgets/Machine/EMRBaseMachineTaskWidget.h"
#include "GameplayTagContainer.h"
#include "EMRXRayMachineTaskWidget.generated.h"

class UGameplayAbility;
class UButton;
class UImage;
class UCanvasPanel;
class UEMRXRayPieceWidget;

/**
 * Piece data for X-Ray puzzle
 */
USTRUCT(BlueprintType)
struct FEMRXRayPieceData
{
    GENERATED_BODY()

    /** Unique ID for this piece */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 PieceID = 0;

    /** Correct position in the grid */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector2D CorrectPosition = FVector2D::ZeroVector;

    /** Current position (can be moved by player) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector2D CurrentPosition = FVector2D::ZeroVector;

    /** Texture for this piece */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TObjectPtr<UTexture2D> PieceTexture = nullptr;

	/** UV coordinates for texture slicing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D UVPosition = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D UVSize = FVector2D::ZeroVector;

    /** Is piece correctly placed? */
    UPROPERTY(BlueprintReadOnly)
    bool bCorrectlyPlaced = false;
};

/**
 * Widget for XRay machine minigame
 * Player reassembles scattered X-Ray pieces into complete radiograph
 */

UCLASS()
class LOD_API UEMRXRayMachineTaskWidget : public UEMRBaseMachineTaskWidget
{
    GENERATED_BODY()

public:
    virtual void InitializeMachineWidget(AEMRPatient* Patient) override;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    /** Validate puzzle completion before submission */
    virtual bool CanSubmitResults_Implementation(const TArray<FGameplayTag>& Results) const override;

    /** Initialize puzzle pieces based on patient pathology */
    UFUNCTION(BlueprintCallable, Category = "EMR|XRay")
    void InitializePuzzle();

	UFUNCTION(BlueprintCallable, Category = "EMR|XRay")
	void GeneratePuzzlePieces(UTexture2D* FullXRayTexture);
	
    /** Shuffle pieces randomly on canvas */
    UFUNCTION(BlueprintCallable, Category = "EMR|XRay")
    void ShufflePieces();
	
    UFUNCTION(BlueprintCallable, Category = "EMR|XRay")
    void OnPiecePickedUp(UEMRXRayPieceWidget* PieceWidget);
	
    UFUNCTION(BlueprintCallable, Category = "EMR|XRay")
    void OnPieceDropped(UEMRXRayPieceWidget* PieceWidget, FVector2D DropPosition);

    UFUNCTION(BlueprintPure, Category = "EMR|XRay")
    bool IsPieceCorrectlyPlaced(const FEMRXRayPieceData& PieceData, FVector2D CurrentPosition) const;
	
    UFUNCTION(BlueprintPure, Category = "EMR|XRay")
    bool IsPuzzleComplete() const;

    UFUNCTION(BlueprintPure, Category = "EMR|XRay")
    float GetCompletionPercentage() const;

    UFUNCTION(BlueprintCallable, Category = "EMR|XRay")
    void OnValidateButtonClicked();

    UFUNCTION(BlueprintCallable, Category = "EMR|XRay")
    void OnCloseButtonClicked();

	UFUNCTION(BlueprintCallable, Category = "EMR|XRay")
	void OnPuzzleCompleted();
	
private:
	void CreatePieceWidgets();
	
    UPROPERTY()
    TArray<FEMRXRayPieceData> PuzzlePieces;

    /** Widget references for puzzle pieces */
    UPROPERTY()
    TArray<TObjectPtr<UEMRXRayPieceWidget>> PieceWidgets;

    /** Currently dragged piece */
    UPROPERTY()
    TObjectPtr<UEMRXRayPieceWidget> CurrentlyDraggedPiece;

	
    /** UI Widgets */
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCanvasPanel> Canvas_PuzzleArea;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> Image_CompletedXRay;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Validate;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Close;

	
    /** Puzzle configuration */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Puzzle")
    int32 GridColumns = 3;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Puzzle")
    int32 GridRows = 3;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Puzzle")
    float SnapTolerance = 50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Puzzle")
    float PieceSize = 200.0f;



    /** Map pathologies to X-Ray textures */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Data", meta = (Categories = "EMR.Patient.Pathology"))
    TMap<FGameplayTag, TObjectPtr<UTexture2D>> PathologyToXRayTextureMap;

    /** Widget class for puzzle pieces */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|UI")
    TSubclassOf<UEMRXRayPieceWidget> PieceWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay")
	TSubclassOf<UGameplayAbility> XRayAbilityClass;
};