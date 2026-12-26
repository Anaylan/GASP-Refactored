// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "Chaos/ChaosEngineInterface.h"
#include "Foley/GASPFoleyTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "GASPFoleySubsystem.generated.h"

class AActor;
class UGASPFoleyEffectsSet;
class UGASPFoleyLibrary;
class USceneComponent;
struct FGameplayTag;
struct FGameplayTagContainer;
struct FGASPFootstepDecalSettings;
struct FGASPFootstepEffectsSettings;
struct FGASPFoleyParticleSettings;
struct FGASPFootstepSoundSettings;
struct FStreamableHandle;

/** Plays the foley events of a world. */
UCLASS()
class GASP_API UGASPFoleySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Plays the sets that the libraries have for the event. A set returned by the owner replaces them all.
	 * Never waits for loading: what is not in memory yet is requested and skipped. Returns one entry for each effect.
	 */
	TArray<FGASPFoleyOut> PlayEvent(AActor& Owner, const FGameplayTag& Event,
	                                const TArray<TObjectPtr<UGASPFoleyLibrary>>& Libraries,
	                                USceneComponent& AttachComponent, const FName SocketName,
	                                const EPhysicalSurface Surface, const FGASPFoleyParams& Params);

	/** Starts streaming in the assets, so that they are ready by the first event. Held until UnloadAssets or the end of the world. */
	void LoadAssets(const AActor* Owner, const TArray<FSoftObjectPath>& AssetPaths);

	/** Releases the assets of the owner. Those no other owner needs leave memory with the next garbage collection. */
	void UnloadAssets(const AActor* Owner);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;

private:
	static FGameplayTagContainer GetOwnerTags(const AActor& Owner);

	/** Null when the owner leaves the event to the libraries. */
	static const UGASPFoleyEffectsSet* GetOwnerEffects(AActor& Owner, const FGameplayTag& Event);

	/** Plays the parts of the effect enabled in Params. */
	FGASPFoleyOut PlayEffects(const FGASPFootstepEffectsSettings& Effects, USceneComponent& AttachComponent,
	                          const FName SocketName, const FGASPFoleyParams& Params) const;

	static UAudioComponent* SpawnSound(const FGASPFootstepSoundSettings& Settings, USceneComponent& AttachComponent,
	                                   const FName SocketName, const FGASPFoleyParams& Params);

	UDecalComponent* SpawnDecal(const FGASPFootstepDecalSettings& Settings, const FTransform& EffectTransform,
	                            const FName SocketName) const;

	UNiagaraComponent* SpawnParticles(const FGASPFoleyParticleSettings& Settings,
	                                  const FTransform& EffectTransform) const;

	/** Requested assets of each owner. The handles keep them in memory. */
	TMap<FObjectKey, TMap<FSoftObjectPath, TSharedPtr<FStreamableHandle>>> AssetHandles;
};
