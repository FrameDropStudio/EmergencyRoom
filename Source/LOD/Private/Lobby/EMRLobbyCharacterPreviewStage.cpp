#include "Lobby/EMRLobbyCharacterPreviewStage.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/ShapeComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

namespace
{
    void GatherAttachedActors(AActor* RootActor, TArray<AActor*>& OutActors)
    {
        if (!RootActor)
        {
            return;
        }

        TArray<AActor*> Stack;
        Stack.Add(RootActor);

        while (!Stack.IsEmpty())
        {
            AActor* Current = Stack.Pop(false);
            if (!Current || OutActors.Contains(Current))
            {
                continue;
            }

            OutActors.Add(Current);

            TArray<AActor*> Attached;
            Current->GetAttachedActors(Attached);
            for (AActor* Child : Attached)
            {
                if (Child && !OutActors.Contains(Child))
                {
                    Stack.Add(Child);
                }
            }
        }
    }

    bool IsGroomLikeComponent(const UActorComponent* Component)
    {
        if (!Component)
        {
            return false;
        }

        const FString ClassName = Component->GetClass()->GetName();
        return ClassName.Contains(TEXT("Groom")) || ClassName.Contains(TEXT("HairStrands"));
    }
}
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/EMRLobbyGameState.h"
#include "Lobby/EMRLobbyCharacterCatalog.h"
#include "Math/RotationMatrix.h"
#include "TimerManager.h"
#include "Characters/Player/EMRPlayerCharacter.h"

AEMRLobbyCharacterPreviewStage::AEMRLobbyCharacterPreviewStage()
{
    bReplicates = false;

	PreviewMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("PreviewMesh"));
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
	

    SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
    SceneCapture->SetupAttachment(Root);
    SceneCapture->bCaptureEveryFrame = true;
    SceneCapture->bCaptureOnMovement = false;

    // Render the full scene (no ShowOnly/Hidden lists) so Blueprint lights affect the preview.
    SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;

    // Use the same path as the main viewport (tonemapped) for a stable UI texture.
    SceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;

    SceneCapture->PostProcessSettings.bOverride_VignetteIntensity = true;
    SceneCapture->PostProcessSettings.VignetteIntensity = 0.0f;

    // Reduce sources of purple/invalid color when used in UMG.
    SceneCapture->ShowFlags.SetAtmosphere(false);
    SceneCapture->ShowFlags.SetFog(false);
    SceneCapture->ShowFlags.SetBloom(true);
    SceneCapture->ShowFlags.SetTemporalAA(true);
    SceneCapture->ShowFlags.SetAntiAliasing(true);
}

void AEMRLobbyCharacterPreviewStage::SetCharacterIndex(int32 NewIndex)
{
    CharacterIndex = NewIndex;
    ApplyCharacterDefinition();
    RequestPreviewCapture();
}

void AEMRLobbyCharacterPreviewStage::SetRenderTarget(UTextureRenderTarget2D* InRenderTarget)
{
    RenderTarget = InRenderTarget;
    if (SceneCapture)
    {
        SceneCapture->TextureTarget = RenderTarget;
    }
}

void AEMRLobbyCharacterPreviewStage::CapturePreview()
{
    if (SceneCapture)
    {
        SceneCapture->CaptureScene();
    }
}

void AEMRLobbyCharacterPreviewStage::SetPreviewCaptureEnabled(bool bEnabled)
{
    bPreviewCaptureEnabled = bEnabled;
    if (SceneCapture)
    {
        SceneCapture->bCaptureEveryFrame = bEnabled;
    }
}

void AEMRLobbyCharacterPreviewStage::RequestPreviewCapture()
{
    if (!SceneCapture)
    {
        return;
    }

    CapturePreview();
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
        ResolvedIndex = 0;
    }

    const FLobbyCharacterDefinition* Definition = Catalog->GetCharacterDefinition(ResolvedIndex);
    if (!Definition)
    {
        DestroyPreviewActor();
        PreviewMesh->SetSkeletalMesh(nullptr);
        return;
    }

    if (Definition->PlayerCharacterClass)
    {
        bool bSpawned = false;
        if (GetNetMode() != NM_DedicatedServer)
        {
            UClass* DesiredClass = Definition->PlayerCharacterClass;
            if (PreviewActor.IsValid() && PreviewActor->GetClass() == DesiredClass)
            {
                bSpawned = true;
            }
            else
            {
                DestroyPreviewActor();

                if (UWorld* World = GetWorld())
                {
                    FActorSpawnParameters SpawnParams;
                    SpawnParams.Owner = this;
                    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

                    if (AActor* SpawnedActor = World->SpawnActor<AActor>(DesiredClass, GetActorTransform(), SpawnParams))
                    {
                        SpawnedActor->SetReplicates(false);
                        SpawnedActor->AttachToActor(this, FAttachmentTransformRules::KeepRelativeTransform);
                        SpawnedActor->SetActorRelativeLocation(Definition->RelativeTransform.GetLocation());
                        SpawnedActor->SetActorRelativeRotation(FRotator::ZeroRotator);
                        SpawnedActor->SetActorRelativeScale3D(FVector::OneVector);
                        SpawnedActor->AddActorLocalRotation(Definition->PreviewRotationOffset);
                        SpawnedActor->SetActorHiddenInGame(false);
                        SpawnedActor->SetActorEnableCollision(false);
                        SpawnedActor->SetActorTickEnabled(true);

                        PreviewActor = SpawnedActor;
                        bSpawned = true;
                    }
                }
            }
        }

        if (!bSpawned)
        {
            static bool bWarnedPreviewSpawnFail = false;
            if (!bWarnedPreviewSpawnFail)
            {
                UE_LOG(LogTemp, Warning, TEXT("[LobbyCharacterPreview] Failed to spawn preview character actor."));
                bWarnedPreviewSpawnFail = true;
            }
        }

        if (SceneCapture)
        {
            SceneCapture->ClearHiddenComponents();
            if (AActor* SpawnedPreviewActor = PreviewActor.Get())
            {
                TArray<AActor*> ActorHierarchy;
                GatherAttachedActors(SpawnedPreviewActor, ActorHierarchy);
                for (AActor* HierarchyActor : ActorHierarchy)
                {
                    if (!HierarchyActor)
                    {
                        continue;
                    }

                    TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(HierarchyActor);
                    for (UPrimitiveComponent* Component : PrimitiveComponents)
                    {
                        if (!Component)
                        {
                            continue;
                        }

                        if (Component->IsA<USkinnedMeshComponent>() || Component->IsA<UShapeComponent>() || IsGroomLikeComponent(Component))
                        {
                            continue;
                        }

                        if (Component->IsA<UCameraComponent>() || Component->IsA<USpringArmComponent>())
                        {
                            SceneCapture->HideComponent(Component);
                            continue;
                        }
                    }
                }
            }
        }
        UpdateCameraForMesh();
        return;
    }

    DestroyPreviewActor();
    PreviewMesh->SetVisibility(true, true);
    if (SceneCapture)
    {
        SceneCapture->ClearHiddenComponents();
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

    const float HalfFOVRadians = FMath::DegreesToRadians(FMath::Max(PreviewFOV, 5.f) * 0.5f);
    float Radius = PreviewMesh->Bounds.SphereRadius;
    FVector Target = PreviewMesh->Bounds.Origin;

    if (AActor* SpawnedPreviewActor = PreviewActor.Get())
    {
        FBox Bounds(ForceInit);
        bool bHasBounds = false;

        TInlineComponentArray<USkinnedMeshComponent*> SkinnedComponents(SpawnedPreviewActor);
        for (USkinnedMeshComponent* Component : SkinnedComponents)
        {
            if (!Component || !Component->IsRegistered())
            {
                continue;
            }

            const FBoxSphereBounds ComponentBounds = Component->Bounds;
            if (ComponentBounds.SphereRadius > KINDA_SMALL_NUMBER)
            {
                Bounds += ComponentBounds.GetBox();
                bHasBounds = true;
            }
        }

        if (!bHasBounds)
        {
        	Bounds = SpawnedPreviewActor->GetComponentsBoundingBox(true);
        	bHasBounds = (Bounds.IsValid != 0);
        }

        if (bHasBounds)
        {
            Target = Bounds.GetCenter();
            Radius = Bounds.GetExtent().Size();
        }
    }
    if (Radius <= KINDA_SMALL_NUMBER)
    {
        Radius = 50.f;
    }

    float Distance = Radius / FMath::Tan(HalfFOVRadians);
    Distance *= CameraDistanceMultiplier;

    const FVector CameraLocation = Target + FVector(0.f, -Distance, 0.f) + CameraOffset;
    const FRotator CameraRotation = FRotationMatrix::MakeFromX(Target - CameraLocation).Rotator();

    SceneCapture->SetWorldLocationAndRotation(CameraLocation, CameraRotation);
}

void AEMRLobbyCharacterPreviewStage::DestroyPreviewActor()
{
    if (AActor* SpawnedActor = PreviewActor.Get())
    {
        SpawnedActor->Destroy();
    }

    PreviewActor.Reset();
}
