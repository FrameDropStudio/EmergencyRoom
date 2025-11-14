
#include "Widgets/Machine/XRay/EMRXRayMachineTaskWidget.h"

#include "EMRTags.h"
#include "Widgets/Machine/XRay/EMRXRayPieceWidget.h"
#include "AI/EMRPatient.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Data/Patient/EMRPatientData.h"
#include "GAS/Abilities/EMRGameplayAbility_PerformXRay.h"
#include "Player/EMRPlayerCharacter.h"
#include "Player/EMRPlayerController.h"



void UEMRXRayMachineTaskWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (Button_Validate)
    {
        Button_Validate->OnClicked.AddDynamic(this, &UEMRXRayMachineTaskWidget::OnValidateButtonClicked);
    }

    if (Button_Close)
    {
        Button_Close->OnClicked.AddDynamic(this, &UEMRXRayMachineTaskWidget::OnCloseButtonClicked);
    }
}


void UEMRXRayMachineTaskWidget::NativeDestruct()
{
    if (Button_Validate)
    {
        Button_Validate->OnClicked.RemoveDynamic(this, &UEMRXRayMachineTaskWidget::OnValidateButtonClicked);
    }

    if (Button_Close)
    {
        Button_Close->OnClicked.RemoveDynamic(this, &UEMRXRayMachineTaskWidget::OnCloseButtonClicked);
    }

    // Cleanup widgets
    for (UEMRXRayPieceWidget* Widget : PieceWidgets)
    {
        if (Widget)
        {
            Widget->RemoveFromParent();
        }
    }

    PuzzlePieces.Empty();
    PieceWidgets.Empty();
    CurrentlyDraggedPiece = nullptr;

    Super::NativeDestruct();
}


void UEMRXRayMachineTaskWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
}


void UEMRXRayMachineTaskWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
    Super::InitializeMachineWidget(Patient);

    if (!Patient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] InitializeMachineWidget called with null patient"));
        return;
    }

	CurrentPatient = Patient;
    InitializePuzzle();
}


void UEMRXRayMachineTaskWidget::InitializePuzzle()
{
    if (!CurrentPatient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] Cannot initialize puzzle without patient"));
        return;
    }

    const UEMRPatientData* PatientData = CurrentPatient->GetPatientData();
    if (!PatientData)
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] Patient has no data"));
        return;
    }

    FGameplayTagContainer PatientPathologies = PatientData->GetPathologies();
    if (PatientPathologies.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] Patient has no pathologies"));
        return;
    }

    const FGameplayTagContainer* PathologiesThatRequireXRay = MachineToPathologyMap.Find(EMRTags::Machine::XRay::Root);
    if (!PathologiesThatRequireXRay)
    {
        UE_LOG(LogTemp, Error, TEXT("[XRayWidget] XRay machine not found in MachineToPathologyMap"));
        return;
    }
	
    FGameplayTag TargetPathology;
    for (const FGameplayTag& Pathology : PatientPathologies)
    {
        if (PathologiesThatRequireXRay->HasTag(Pathology))
        {
            TargetPathology = Pathology;
            break;
        }
    }

    if (!TargetPathology.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] No XRay-compatible pathology found for patient"));
        return;
    }


	TObjectPtr<UTexture2D>* FoundTexture = PathologyToXRayTextureMap.Find(TargetPathology);
    if (!FoundTexture || !*FoundTexture)
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] No X-Ray texture found for pathology: %s"), 
            *TargetPathology.ToString());
        return;
    }

    UTexture2D* FullXRayTexture = *FoundTexture;
    UE_LOG(LogTemp, Log, TEXT("[XRayWidget] Using X-Ray texture for pathology: %s"), 
        *TargetPathology.ToString());

	
    // Clear previous puzzle
    for (UEMRXRayPieceWidget* Widget : PieceWidgets)
    {
        if (Widget)
        {
            Widget->RemoveFromParent();
        }
    }
    PuzzlePieces.Empty();
    PieceWidgets.Empty();
    CurrentlyDraggedPiece = nullptr;


    GeneratePuzzlePieces(FullXRayTexture);
}


void UEMRXRayMachineTaskWidget::GeneratePuzzlePieces(UTexture2D* FullXRayTexture)
{
	if (!FullXRayTexture || !Canvas_PuzzleArea)
	{
		UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] Cannot generate puzzle: missing texture or canvas"));
		return;
	}

	const int32 TextureWidth = FullXRayTexture->GetSizeX();
	const int32 TextureHeight = FullXRayTexture->GetSizeY();
	
	const float PieceWidth = static_cast<float>(TextureWidth) / GridColumns;
	const float PieceHeight = static_cast<float>(TextureHeight) / GridRows;

	const float UVStepX = 1.0f / GridColumns;
	const float UVStepY = 1.0f / GridRows;

	UE_LOG(LogTemp, Warning, TEXT("[DEBUG] Texture Size: %dx%d | Grid: %dx%d | Piece Size: %.2fx%.2f"),
		TextureWidth, TextureHeight, GridColumns, GridRows, PieceWidth, PieceHeight);
	
	PuzzlePieces.Empty();
	int32 PieceID = 0;

	// Generate Data for each Puzzle Piece
	for (int32 Row = 0; Row < GridRows; ++Row)
	{
		for (int32 Col = 0; Col < GridColumns; ++Col)
		{
			FEMRXRayPieceData PieceData;
			PieceData.PieceID = PieceID++;
			PieceData.CorrectPosition = FVector2D(Col * PieceWidth, Row * PieceHeight);
			PieceData.CurrentPosition = PieceData.CorrectPosition;
			PieceData.PieceTexture = FullXRayTexture;
			PieceData.bCorrectlyPlaced = false;

			PieceData.UVPosition = FVector2D(Col * UVStepX, Row * UVStepY);
			PieceData.UVSize = FVector2D(UVStepX, UVStepY);

			UE_LOG(LogTemp, Warning, TEXT("[DEBUG] Piece %d | UV Pos: (%.3f, %.3f) | UV Size: (%.3f, %.3f) | Correct Pos: (%.2f, %.2f)"),
			   PieceData.PieceID, PieceData.UVPosition.X, PieceData.UVPosition.Y,
			   PieceData.UVSize.X, PieceData.UVSize.Y,
			   PieceData.CorrectPosition.X, PieceData.CorrectPosition.Y);
			
			PuzzlePieces.Add(PieceData);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[XRayWidget] Generated %d puzzle pieces (%dx%d grid)"), PuzzlePieces.Num(), GridRows, GridColumns);

	CreatePieceWidgets();

	FTimerHandle ShuffleTimerHandle;
	GetWorld()->GetTimerManager().SetTimer(ShuffleTimerHandle, [this]()
	{
		ShufflePieces();
	}, 1.f, false);
}


bool UEMRXRayMachineTaskWidget::IsPieceCorrectlyPlaced(const FEMRXRayPieceData& PieceData, FVector2D CurrentPosition) const
{
	const float Distance = FVector2D::Distance(CurrentPosition, PieceData.CorrectPosition);
	return Distance <= SnapTolerance;
}


void UEMRXRayMachineTaskWidget::OnPuzzleCompleted()
{
	UE_LOG(LogTemp, Log, TEXT("[XRayWidget] Puzzle completed!"));
	
	if (Button_Validate)
	{
		Button_Validate->SetIsEnabled(true);
	}

	if (Image_CompletedXRay)
	{
		Image_CompletedXRay->SetVisibility(ESlateVisibility::Visible);
	}
}


void UEMRXRayMachineTaskWidget::CreatePieceWidgets()
{
    if (!PieceWidgetClass || !Canvas_PuzzleArea)
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] Missing PieceWidgetClass or Canvas_PuzzleArea"));
        return;
    }


	const UTexture2D* FirstTexture = PuzzlePieces.Num() > 0 ? PuzzlePieces[0].PieceTexture : nullptr;
	if (!FirstTexture)
	{
		return;
	}

	const float ActualPieceWidth = static_cast<float>(FirstTexture->GetSizeX()) / GridColumns;
	const float ActualPieceHeight = static_cast<float>(FirstTexture->GetSizeY()) / GridRows;

	UE_LOG(LogTemp, Warning, TEXT("[DEBUG] Widget Creation | Piece Size: %.2fx%.2f | Total Pieces: %d"),
		ActualPieceWidth, ActualPieceHeight, PuzzlePieces.Num());
	
	for (const FEMRXRayPieceData& PieceData : PuzzlePieces)
	{
		UEMRXRayPieceWidget* PieceWidget = CreateWidget<UEMRXRayPieceWidget>(this, PieceWidgetClass);
		if (PieceWidget)
		{
			PieceWidget->InitializePiece(PieceData);

			UCanvasPanelSlot* CanvasSlot = Canvas_PuzzleArea->AddChildToCanvas(PieceWidget);
			if (CanvasSlot)
			{
				CanvasSlot->SetSize(FVector2D(ActualPieceWidth, ActualPieceHeight));
				CanvasSlot->SetPosition(PieceData.CurrentPosition);

				UE_LOG(LogTemp, Warning, TEXT("[DEBUG] Widget %d | Slot Size: %.2fx%.2f | Slot Pos: (%.2f, %.2f)"),
					PieceData.PieceID, ActualPieceWidth, ActualPieceHeight,
					PieceData.CurrentPosition.X, PieceData.CurrentPosition.Y);
			}

			PieceWidget->OnPiecePickedUp.AddDynamic(this, &UEMRXRayMachineTaskWidget::OnPiecePickedUp);
			PieceWidget->OnPieceDropped.AddDynamic(this, &UEMRXRayMachineTaskWidget::OnPieceDropped);

			PieceWidgets.Add(PieceWidget);
		}
	}

    UE_LOG(LogTemp, Log, TEXT("[XRayWidget] Created %d piece widgets"), PieceWidgets.Num());
}


void UEMRXRayMachineTaskWidget::ShufflePieces()
{
    if (!Canvas_PuzzleArea)
    {
        return;
    }

    FVector2D CanvasSize = Canvas_PuzzleArea->GetCachedGeometry().GetLocalSize();

	UE_LOG(LogTemp, Warning, TEXT("[DEBUG] Shuffle | Canvas Size: %.2fx%.2f | PieceSize: %.2f"),
		CanvasSize.X, CanvasSize.Y, PieceSize);

	
    for (int32 PieceID = 0; PieceID < PuzzlePieces.Num(); ++PieceID)
    {
    	const float RandomX = FMath::RandRange(0.0f, static_cast<float>(FMath::Max(0.0f, CanvasSize.X - PieceSize)));
    	const float RandomY = FMath::RandRange(0.0f, static_cast<float>(FMath::Max(0.0f, CanvasSize.Y - PieceSize)));
        const FVector2D RandomPos = FVector2D(RandomX, RandomY);

    	UE_LOG(LogTemp, Warning, TEXT("[DEBUG] Shuffle Piece %d | Random Pos: (%.2f, %.2f)"),
			PieceID, RandomPos.X, RandomPos.Y);
    	
        PuzzlePieces[PieceID].CurrentPosition = RandomPos;
        PuzzlePieces[PieceID].bCorrectlyPlaced = false;

        if (PieceWidgets.IsValidIndex(PieceID))
        {
            PieceWidgets[PieceID]->SetCurrentPosition(RandomPos);
            
            if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(PieceWidgets[PieceID]->Slot))
            {
                CanvasSlot->SetPosition(RandomPos);
            }
        }
    }

    UE_LOG(LogTemp, Log, TEXT("[XRayWidget] Shuffled %d pieces"), PuzzlePieces.Num());
}


void UEMRXRayMachineTaskWidget::OnPiecePickedUp(UEMRXRayPieceWidget* PieceWidget)
{
	if (!PieceWidget)
	{
		return;
	}

	if (CurrentlyDraggedPiece && CurrentlyDraggedPiece != PieceWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] Forcing stop drag on piece %d (new piece picked up)"), CurrentlyDraggedPiece->GetPieceID());
		CurrentlyDraggedPiece->StopDragging();
	}
	
	CurrentlyDraggedPiece = PieceWidget;

	// Bring to front
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(PieceWidget->Slot))
	{
		CanvasSlot->SetZOrder(1000);
	}

	UE_LOG(LogTemp, Log, TEXT("[XRayWidget] Picked up piece %d"), PieceWidget->GetPieceID());
}


void UEMRXRayMachineTaskWidget::OnPieceDropped(UEMRXRayPieceWidget* PieceWidget, FVector2D DropPosition)
{
	if (!PieceWidget)
	{
		return;
	}

	const int32 PieceID = PieceWidget->GetPieceID();
	if (!PuzzlePieces.IsValidIndex(PieceID))
	{
		UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] Invalid piece ID: %d"), PieceID);
		return;
	}

	FEMRXRayPieceData& PieceData = PuzzlePieces[PieceID];

	if (IsPieceCorrectlyPlaced(PieceData, DropPosition))
	{
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(PieceWidget->Slot))
		{
			CanvasSlot->SetPosition(PieceData.CorrectPosition);
			CanvasSlot->SetZOrder(-1);
		}

		PieceWidget->SetCurrentPosition(PieceData.CorrectPosition);
		PieceData.bCorrectlyPlaced = true;
		PieceData.CurrentPosition = PieceData.CorrectPosition;
		PieceWidget->SetCorrectlyPlaced(true);

		if (IsPuzzleComplete())
		{
			OnPuzzleCompleted();
		}
	}
	else
	{
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(PieceWidget->Slot))
		{
			CanvasSlot->SetZOrder(0);
		}

		PieceData.CurrentPosition = DropPosition;
		PieceData.bCorrectlyPlaced = false;
		PieceWidget->SetCorrectlyPlaced(false);
	}

	CurrentlyDraggedPiece = nullptr;
}


bool UEMRXRayMachineTaskWidget::IsPuzzleComplete() const
{
    if (PuzzlePieces.IsEmpty())
    {
        return false;
    }

    for (const FEMRXRayPieceData& PieceData : PuzzlePieces)
    {
        if (!PieceData.bCorrectlyPlaced)
        {
            return false;
        }
    }

    return true;
}


float UEMRXRayMachineTaskWidget::GetCompletionPercentage() const
{
    if (PuzzlePieces.IsEmpty())
    {
        return 0.0f;
    }

    int32 CorrectCount = 0;
    for (const FEMRXRayPieceData& PieceData : PuzzlePieces)
    {
        if (PieceData.bCorrectlyPlaced)
        {
            ++CorrectCount;
        }
    }

    return static_cast<float>(CorrectCount) / static_cast<float>(PuzzlePieces.Num()) * 100.0f;
}


void UEMRXRayMachineTaskWidget::OnValidateButtonClicked()
{
    if (!IsPuzzleComplete())
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] Puzzle not complete - %.1f%% done"), GetCompletionPercentage());
        return;
    }

    if (!CurrentPatient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[XRayWidget] No patient assigned"));
        return;
    }

	AEMRPlayerController* PC = Cast<AEMRPlayerController>(GetOwningPlayer());
	if (!PC)
	{
		return;
	}

	AEMRPlayerCharacter* PlayerCharacter = PC->GetPawn<AEMRPlayerCharacter>();
	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("[XRayWidget] No player character"));
		return;
	}

	UAbilitySystemComponent* ASC = PlayerCharacter->GetAbilitySystemComponent();
	if (!ASC)
	{
		UE_LOG(LogTemp, Error, TEXT("[XRayWidget] Player has no ASC"));
		return;
	}
	
	FGameplayEventData EventData;
	EventData.Target = CurrentPatient;
	EventData.Instigator = PC->GetPawn();

	if (!XRayAbilityClass) { return; }
	FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass(XRayAbilityClass);
	if (Spec)
	{
		ASC->TriggerAbilityFromGameplayEvent(
			Spec->Handle,
			ASC->AbilityActorInfo.Get(),
			EMRTags::Abilities::Exam::XRay,
			&EventData,
			*ASC);

		UE_LOG(LogTemp, Log, TEXT("[XRayWidget] Triggered GA_PerformXRay for patient %s"),
			*CurrentPatient->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[XRayWidget] GA_PerformXRay not found in player's ASC"));
	}
}


void UEMRXRayMachineTaskWidget::OnCloseButtonClicked()
{
    UE_LOG(LogTemp, Log, TEXT("[XRayWidget] Close button clicked"));

    if (APlayerController* PC = GetOwningPlayer())
    {
        if (AEMRPlayerController* EMRPC = Cast<AEMRPlayerController>(PC))
        {
            EMRPC->CloseMachineInteractionUI();
        }
    }
}


bool UEMRXRayMachineTaskWidget::CanSubmitResults_Implementation(const TArray<FGameplayTag>& Results) const
{
    // Must complete the puzzle to submit
    return IsPuzzleComplete();
}
