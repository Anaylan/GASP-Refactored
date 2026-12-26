// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "GameplayTagContainer.h"
#include "Chaos/ChaosEngineInterface.h"
#include "Foley/GASPFoleyTypes.h"
#include "UObject/Interface.h"
#include "GASPFoleyInterface.generated.h"

class USceneComponent;

UINTERFACE(MinimalAPI, Blueprintable)
class UGASPFoleyInterface : public UInterface
{
	GENERATED_BODY()
};

/** Plays foley events. The foley notify calls the owner of the mesh and each of its components that implement it. */
class GASP_API IGASPFoleyInterface
{
	GENERATED_BODY()

public:
	/**
	 * Plays the event at the socket with the effects of the surface. Returns one entry for each effect found for the
	 * event; its components are null for the parts that did not spawn.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Foley", Meta = (AutoCreateRefTerm = "Params"))
	TArray<FGASPFoleyOut> PlayFoley(const FGameplayTag Event, USceneComponent* AttachComponent, const FName SocketName,
	                                const EPhysicalSurface Surface, const FGASPFoleyParams& Params);
};
