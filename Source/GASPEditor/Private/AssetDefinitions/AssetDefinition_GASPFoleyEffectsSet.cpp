// Copyright Aleksandr "Anaylan" Skobelev.

#include "AssetDefinitions/AssetDefinition_GASPFoleyEffectsSet.h"
#include "Foley/GASPFoleyEffectsSet.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AssetDefinition_GASPFoleyEffectsSet)

#define LOCTEXT_NAMESPACE "AssetDefinition_GASPFoleyEffectsSet"

FText UAssetDefinition_GASPFoleyEffectsSet::GetAssetDisplayName() const
{
	return LOCTEXT("DisplayName", "GASP Foley Effects Set");
}

FLinearColor UAssetDefinition_GASPFoleyEffectsSet::GetAssetColor() const
{
	return FColor{230, 90, 230};
}

TSoftClassPtr<UObject> UAssetDefinition_GASPFoleyEffectsSet::GetAssetClass() const
{
	return UGASPFoleyEffectsSet::StaticClass();
}

#undef LOCTEXT_NAMESPACE
