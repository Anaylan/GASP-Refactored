// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "GASPDataAssetFactory.h"
#include "GASPFoleyEffectsSetFactory.generated.h"

/** Creates a foley effects set from the Content Browser. */
UCLASS()
class UGASPFoleyEffectsSetFactory : public UGASPDataAssetFactory
{
	GENERATED_BODY()

public:
	UGASPFoleyEffectsSetFactory();
};
