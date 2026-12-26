// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "GASPDataAssetFactory.h"
#include "GASPCharacterSettingsFactory.generated.h"

/** Creates character settings from the Content Browser. */
UCLASS()
class UGASPCharacterSettingsFactory : public UGASPDataAssetFactory
{
	GENERATED_BODY()

public:
	UGASPCharacterSettingsFactory();
};
