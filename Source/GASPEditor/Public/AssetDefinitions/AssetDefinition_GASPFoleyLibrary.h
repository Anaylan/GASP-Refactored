// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "AssetDefinition_GASPFoley.h"
#include "AssetDefinition_GASPFoleyLibrary.generated.h"

/** Shows the foley library as its own asset type in the Content Browser. */
UCLASS()
class UAssetDefinition_GASPFoleyLibrary : public UAssetDefinition_GASPFoley
{
	GENERATED_BODY()

public:
	using Super::GetAssetDisplayName;

	virtual FText GetAssetDisplayName() const override;

	virtual FLinearColor GetAssetColor() const override;

	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
};
