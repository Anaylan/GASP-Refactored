// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "UObject/SoftObjectPath.h"
#include "GASPFoleyLibrary.generated.h"

class UGASPFoleyEffectsSet;

/** Effects of a foley event in a certain context. */
USTRUCT(BlueprintType)
struct GASP_API FGASPFoleyEffects
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GASP")
	FGameplayTag Event;

	/** Tags that the owner must all have. Empty: plays when no other context matches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GASP")
	FGameplayTagContainer Context;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GASP")
	TObjectPtr<UGASPFoleyEffectsSet> EffectsSet;
};

/** Foley effects by event and context. */
UCLASS(BlueprintType)
class GASP_API UGASPFoleyLibrary : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GASP", Meta = (TitleProperty = "Event"))
	TArray<FGASPFoleyEffects> Effects;

	/** Assets of every event. */
	TArray<FSoftObjectPath> GetAssetPaths() const;

	/** Every set whose context matches, or those without a context when none does. */
	TArray<const UGASPFoleyEffectsSet*> FindEffects(const FGameplayTag& Event,
	                                                const FGameplayTagContainer& Context) const;
};
