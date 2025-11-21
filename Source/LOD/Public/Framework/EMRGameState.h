// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/GameState.h"
#include "EMRGameState.generated.h"


class UGameplayEffect;
class UEMRAbilitySystemComponent;
class UEMRTeamAttributeSet;

UCLASS()
class LOD_API AEMRGameState : public AGameStateBase, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AEMRGameState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "EMR|ASC")
	TObjectPtr<UEMRAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, Category = "EMR|ASC")
	TObjectPtr<UEMRTeamAttributeSet> TeamAttributeSet;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ASC")
	TArray<TSubclassOf<UGameplayEffect>> InitTeamEffects;
};
