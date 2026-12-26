// Copyright Aleksandr "Anaylan" Skobelev.

#include "Foley/GASPFoleyLibrary.h"
#include "Foley/GASPFoleyEffectsSet.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GASPFoleyLibrary)

TArray<FSoftObjectPath> UGASPFoleyLibrary::GetAssetPaths() const
{
	TArray<FSoftObjectPath> AssetPaths;
	for (const auto& EventEffects : Effects)
	{
		// Null for a row left without a set
		if (EventEffects.EffectsSet)
		{
			AssetPaths.Append(EventEffects.EffectsSet->GetAssetPaths());
		}
	}
	return AssetPaths;
}

TArray<const UGASPFoleyEffectsSet*> UGASPFoleyLibrary::FindEffects(const FGameplayTag& Event,
                                                                   const FGameplayTagContainer& Context) const
{
	TArray<const UGASPFoleyEffectsSet*> DefaultSets;
	TArray<const UGASPFoleyEffectsSet*> ContextSets;
	for (const auto& EventEffects : Effects)
	{
		if (!EventEffects.EffectsSet || !Event.MatchesTagExact(EventEffects.Event))
		{
			continue;
		}

		if (EventEffects.Context.IsEmpty())
		{
			DefaultSets.Add(EventEffects.EffectsSet);
		}
		else if (Context.HasAllExact(EventEffects.Context))
		{
			ContextSets.Add(EventEffects.EffectsSet);
		}
	}
	return ContextSets.IsEmpty() ? DefaultSets : ContextSets;
}
