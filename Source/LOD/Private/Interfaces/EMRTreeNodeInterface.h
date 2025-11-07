
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EMRTreeNodeInterface.generated.h"

// This class does not need to be modified.
UINTERFACE()
class UEMRTreeNodeInterface : public UInterface
{
	GENERATED_BODY()
};


class LOD_API IEMRTreeNodeInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	virtual UUserWidget* CreateTreeNodeWidget() const = 0;
	virtual TArray<const IEMRTreeNodeInterface*> GetParentNodes() const = 0;
	virtual TArray<const IEMRTreeNodeInterface*> GetChildNodes() const = 0;
	virtual UObject* GetNodeObject() const = 0;
};
