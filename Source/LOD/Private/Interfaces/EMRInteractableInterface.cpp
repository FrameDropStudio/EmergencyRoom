// Fill out your copyright notice in the Description page of Project Settings.


#include "Interfaces/EMRInteractableInterface.h"


// Add default functionality here for any IEMRInteractableInterface functions that are not pure virtual.
FText IEMRInteractableInterface::GetInteractableDisplayName_Implementation() const
{
        return FText::GetEmpty();
}

bool IEMRInteractableInterface::IsInteractableEnabled_Implementation() const
{
        return true;
}

FLinearColor IEMRInteractableInterface::GetInteractableHighlightColor_Implementation() const
{
        return FLinearColor::White;
}
