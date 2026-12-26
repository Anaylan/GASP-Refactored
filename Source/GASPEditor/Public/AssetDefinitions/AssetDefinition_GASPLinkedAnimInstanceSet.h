// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "AssetDefinition_GASP.h"
#include "AssetDefinition_GASPLinkedAnimInstanceSet.generated.h"

/** Shows the linked anim instance set as its own asset type in the Content Browser. */
UCLASS()
class UAssetDefinition_GASPLinkedAnimInstanceSet : public UAssetDefinition_GASP
{
	GENERATED_BODY()

public:
	using Super::GetAssetDisplayName;

	virtual FText GetAssetDisplayName() const override;

	virtual TSoftClassPtr<UObject> GetAssetClass() const override;

	virtual TConstArrayView<FAssetCategoryPath> GetAssetCategories() const override;
};
