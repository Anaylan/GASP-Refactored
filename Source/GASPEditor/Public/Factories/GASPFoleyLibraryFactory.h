// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "GASPDataAssetFactory.h"
#include "GASPFoleyLibraryFactory.generated.h"

/** Creates a foley library from the Content Browser. */
UCLASS()
class UGASPFoleyLibraryFactory : public UGASPDataAssetFactory
{
	GENERATED_BODY()

public:
	UGASPFoleyLibraryFactory();
};
