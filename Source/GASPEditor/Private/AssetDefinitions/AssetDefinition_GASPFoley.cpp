// Copyright Aleksandr "Anaylan" Skobelev.

#include "AssetDefinitions/AssetDefinition_GASPFoley.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AssetDefinition_GASPFoley)

#define LOCTEXT_NAMESPACE "AssetDefinition_GASPFoley"

TConstArrayView<FAssetCategoryPath> UAssetDefinition_GASPFoley::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[]{MakeCategory(LOCTEXT("SubCategory", "Foley"))};

	return Categories;
}

#undef LOCTEXT_NAMESPACE
