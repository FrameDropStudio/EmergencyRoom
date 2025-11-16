
#include "Character/EMRBaseCharacter.h"

#include "Components/CapsuleComponent.h"
#include "LOD/EMRCollisionChannels.h"

AEMRBaseCharacter::AEMRBaseCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_SpringArm, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Target, ECR_Ignore);
}




void AEMRBaseCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}


void AEMRBaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}


bool AEMRBaseCharacter::IsLocallyControlledByPlayer() const
{
	return GetController() && GetController()->IsLocalPlayerController();
}


void AEMRBaseCharacter::BeginPlay()
{
	Super::BeginPlay();
	RefreshAnimInstanceCache();
	
	if (GetMesh())
	{
		MeshRelativeTransform = GetMesh()->GetRelativeTransform();
	}
}


TObjectPtr<UAnimInstance> AEMRBaseCharacter::GetAvatarAnimInstance()
{
	if (!GetMesh()->GetAnimInstance())
	{
		return nullptr;
	}
	UAnimInstance* AvatarAnimInstance = GetMesh()->GetAnimInstance();
	return AvatarAnimInstance;
}


void AEMRBaseCharacter::RefreshAnimInstanceCache()
{
	if (GetMesh())
	{
		CachedAvatarAnimInstance = GetMesh()->GetAnimInstance();
	}
}








