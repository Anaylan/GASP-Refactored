// Copyright Aleksandr "Anaylan" Skobelev.

#include "AssetDefinitions/AssetDefinition_GASPLinkedAnimInstanceSet.h"
#include "Utils/GASPLinkedAnimInstanceSet.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AssetDefinition_GASPLinkedAnimInstanceSet)

#define LOCTEXT_NAMESPACE "AssetDefinition_GASPLinkedAnimInstanceSet"

FText UAssetDefinition_GASPLinkedAnimInstanceSet::GetAssetDisplayName() const
{
	return LOCTEXT("DisplayName", "GASP Linked Anim Instance Set");
}

TSoftClassPtr<UObject> UAssetDefinition_GASPLinkedAnimInstanceSet::GetAssetClass() const
{
	return UGASPLinkedAnimInstanceSet::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_GASPLinkedAnimInstanceSet::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[]{MakeCategory(LOCTEXT("SubCategory", "Animation"))};

	return Categories;
}

#undef LOCTEXT_NAMESPACE
