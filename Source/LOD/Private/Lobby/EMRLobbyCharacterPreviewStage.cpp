#include "Lobby/EMRLobbyCharacterPreviewStage.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/EMRLobbyGameState.h"
#include "Lobby/EMRLobbyCharacterCatalog.h"
#include "Math/RotationMatrix.h"

AEMRLobbyCharacterPreviewStage::AEMRLobbyCharacterPreviewStage()
{
    bReplicates = false;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    PreviewMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("PreviewMesh"));
    PreviewMesh->SetupAttachment(Root);
    PreviewMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
    SceneCapture->SetupAttachment(Root);
    SceneCapture->bCaptureEveryFrame = true;
    SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    SceneCapture->ShowOnlyComponent(PreviewMesh);
    SceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
    SceneCapture->PostProcessSettings.bOverride_VignetteIntensity = true;
    SceneCapture->PostProcessSettings.VignetteIntensity = 0.0f;
}

void AEMRLobbyCharacterPreviewStage::SetCharacterIndex(int32 NewIndex)
{
    CharacterIndex = NewIndex;
    ApplyCharacterDefinition();
}

void AEMRLobbyCharacterPreviewStage::SetRenderTarget(UTextureRenderTarget2D* InRenderTarget)
{
    RenderTarget = InRenderTarget;
    if (SceneCapture)
    {
        SceneCapture->TextureTarget = RenderTarget;
    }
}

void AEMRLobbyCharacterPreviewStage::ApplyCharacterDefinition()
{
    if (!PreviewMesh)
    {
        return;
    }

    if (SceneCapture && RenderTarget)
    {
        SceneCapture->TextureTarget = RenderTarget;
    }

    const AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr;
    const UEMRLobbyCharacterCatalog* Catalog = LobbyGameState ? LobbyGameState->GetLobbyCharacterCatalog() : nullptr;
    if (!Catalog || Catalog->Characters.IsEmpty())
    {
        static bool bWarnedMissingCatalog = false;
        if (!bWarnedMissingCatalog)
        {
            UE_LOG(LogTemp, Warning, TEXT("[LobbyCharacterPreview] Missing or empty lobby character catalog."));
            bWarnedMissingCatalog = true;
        }
        PreviewMesh->SetSkeletalMesh(nullptr);
        return;
    }

    int32 ResolvedIndex = CharacterIndex;
    if (!Catalog->Characters.IsValidIndex(ResolvedIndex))
    {
        ResolvedIndex = FMath::Clamp(Catalog->DefaultCharacterIndex, 0, Catalog->Characters.Num() - 1);
    }

    const FLobbyCharacterDefinition* Definition = Catalog->GetCharacterDefinition(ResolvedIndex);
    if (!Definition)
    {
        PreviewMesh->SetSkeletalMesh(nullptr);
        return;
    }

    PreviewMesh->SetSkeletalMesh(Definition->SkeletalMesh);
    if (Definition->AnimClass)
    {
        PreviewMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
        PreviewMesh->SetAnimInstanceClass(Definition->AnimClass);
    }
    else
    {
        PreviewMesh->SetAnimInstanceClass(nullptr);
    }

    PreviewMesh->SetRelativeTransform(Definition->RelativeTransform);
    PreviewMesh->AddLocalRotation(Definition->PreviewRotationOffset);

    UpdateCameraForMesh();
}

void AEMRLobbyCharacterPreviewStage::UpdateCameraForMesh()
{
    if (!SceneCapture || !PreviewMesh)
    {
        return;
    }

    SceneCapture->FOVAngle = PreviewFOV;
    SceneCapture->ShowOnlyComponent(PreviewMesh);

    const float HalfFOVRadians = FMath::DegreesToRadians(FMath::Max(PreviewFOV, 5.f) * 0.5f);
    float Radius = PreviewMesh->Bounds.SphereRadius;
    if (Radius <= KINDA_SMALL_NUMBER)
    {
        Radius = 50.f;
    }

    float Distance = Radius / FMath::Tan(HalfFOVRadians);
    Distance *= CameraDistanceMultiplier;

    const FVector Target = PreviewMesh->Bounds.Origin;
    const FVector CameraLocation = Target + FVector(0.f, -Distance, 0.f) + CameraOffset;
    const FRotator CameraRotation = FRotationMatrix::MakeFromX(Target - CameraLocation).Rotator();

    SceneCapture->SetWorldLocationAndRotation(CameraLocation, CameraRotation);
}
