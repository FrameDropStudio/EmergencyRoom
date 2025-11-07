

#include "EMRSceneCaptureActorWidget.h"

#include "SceneCapture/EMRSceneCaptureActor.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Engine/TextureRenderTarget2D.h"

void UEMRSceneCaptureActorWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	SizeBox_Render->SetWidthOverride(RenderSize.X);
	SizeBox_Render->SetHeightOverride(RenderSize.Y);
	
}


void UEMRSceneCaptureActorWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SpawnSceneCaptureActor();
	ConfigureSceneCaptureActor();
	BeginRenderScene();
}


void UEMRSceneCaptureActorWidget::BeginDestroy()
{
	Super::BeginDestroy();

	StopRenderScene();
}


void UEMRSceneCaptureActorWidget::ConfigureSceneCaptureActor()
{
	if (!GetSceneCaptureActor())
	{
		UE_LOG(LogTemp, Warning, TEXT("No RenderActor"))
		return;
	}

	RenderTarget = NewObject<UTextureRenderTarget2D>(this);
	RenderTarget->InitAutoFormat(RenderSize.X, RenderSize.Y);
	RenderTarget->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA8_SRGB;
	GetSceneCaptureActor()->SetRenderTarget(RenderTarget);

	UMaterialInstanceDynamic* DisplayImageDynamicMaterial = Image_Display->GetDynamicMaterial();
	if (DisplayImageDynamicMaterial)
	{
		DisplayImageDynamicMaterial->SetTextureParameterValue(DisplayImageRenderTargetParamName, RenderTarget);
	}
}


void UEMRSceneCaptureActorWidget::BeginRenderScene()
{
	RenderTickFrequency = 1.f / RenderFrameRate;

	const UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(RenderTimerHandle, this, &ThisClass::UpdateSceneCapture, RenderTickFrequency, true);
	}
}


void UEMRSceneCaptureActorWidget::UpdateSceneCapture()
{
	if (GetSceneCaptureActor())
	{
		GetSceneCaptureActor()->UpdateSceneCapture();
	}
}


void UEMRSceneCaptureActorWidget::StopRenderScene()
{
	const UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(RenderTimerHandle);
	}
}
