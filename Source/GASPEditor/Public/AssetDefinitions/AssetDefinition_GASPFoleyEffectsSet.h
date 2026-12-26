// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "AssetDefinition_GASPFoley.h"
#include "AssetDefinition_GASPFoleyEffectsSet.generated.h"

/** Shows the foley effects set as its own asset type in the Content Browser. */
UCLASS()
class UAssetDefinition_GASPFoleyEffectsSet : public UAssetDefinition_GASPFoley
{
	GENERATED_BODY()

public:
	using Super::GetAssetDisplayName;

	virtual FText GetAssetDisplayName() const override;

	virtual FLinearColor GetAssetColor() const override;

	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
};
