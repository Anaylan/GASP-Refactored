// Copyright Aleksandr "Anaylan" Skobelev.

#include "Foley/GASPFoleySubsystem.h"

#include "GameplayTagAssetInterface.h"
#include "GameplayTagContainer.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Components/AudioComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Foley/GASPFoleyEffectsSet.h"
#include "Foley/GASPFoleyLibrary.h"
#include "GameFramework/Actor.h"
#include "Interfaces/GASPFoleyAudioBankInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GASPFoleySubsystem)

TArray<FGASPFoleyOut> UGASPFoleySubsystem::PlayEvent(AActor& Owner, const FGameplayTag& Event,
                                                     const TArray<TObjectPtr<UGASPFoleyLibrary>>& Libraries,
                                                     USceneComponent& AttachComponent, const FName SocketName,
                                                     const EPhysicalSurface Surface, const FGASPFoleyParams& Params)
{
	TArray<const UGASPFoleyEffectsSet*> EffectsSets;
	if (const auto* OwnerEffects = GetOwnerEffects(Owner, Event))
	{
		EffectsSets.Add(OwnerEffects);
	}
	else
	{
		const auto Context{GetOwnerTags(Owner)};
		for (const auto& Library : Libraries)
		{
			// Null for a row left empty in the details panel
			if (Library)
			{
				EffectsSets.Append(Library->FindEffects(Event, Context));
			}
		}
	}

	TArray<FGASPFoleyOut> FoleyOut;
	for (const auto* EffectsSet : EffectsSets)
	{
		if (const auto* Effects = EffectsSet->GetSettingsFromSurface(Surface))
		{
			LoadAssets(&Owner, Effects->GetAssetPaths());
			FoleyOut.Add(PlayEffects(*Effects, AttachComponent, SocketName, Params));
		}
	}
	return FoleyOut;
}

FGameplayTagContainer UGASPFoleySubsystem::GetOwnerTags(const AActor& Owner)
{
	FGameplayTagContainer OwnerTags;
	if (const auto* TagAsset = Cast<IGameplayTagAssetInterface>(&Owner))
	{
		TagAsset->GetOwnedGameplayTags(OwnerTags);
	}
	return OwnerTags;
}

const UGASPFoleyEffectsSet* UGASPFoleySubsystem::GetOwnerEffects(AActor& Owner, const FGameplayTag& Event)
{
	return Owner.Implements<UGASPFoleyAudioBankInterface>()
		       ? IGASPFoleyAudioBankInterface::Execute_GetFootstepEffects(&Owner, Event)
		       : nullptr;
}

FGASPFoleyOut UGASPFoleySubsystem::PlayEffects(const FGASPFootstepEffectsSettings& Effects,
                                               USceneComponent& AttachComponent, const FName SocketName,
                                               const FGASPFoleyParams& Params) const
{
	const auto SocketTransform{AttachComponent.GetSocketTransform(SocketName)};
	// Upright with the owner and turned along the foot
	const FTransform EffectTransform{
		FRotationMatrix::MakeFromZY(AttachComponent.GetOwner()->GetActorUpVector(),
		                            SocketTransform.GetUnitAxis(EAxis::Z)).ToQuat(),
		SocketTransform.GetLocation(), FVector{AttachComponent.GetComponentScale().Z}
	};

	FGASPFoleyOut FoleyOut{};
	if (Params.bSpawnSound)
	{
		FoleyOut.AudioComponent = SpawnSound(Effects.SoundSettings, AttachComponent, SocketName, Params);
	}
	if (Params.bSpawnDecal)
	{
		FoleyOut.DecalComponent = SpawnDecal(Effects.DecalSettings, EffectTransform, SocketName);
	}
	if (Params.bSpawnParticleSystem)
	{
		FoleyOut.NiagaraComponent = SpawnParticles(Effects.ParticleSettings, EffectTransform);
	}
	return FoleyOut;
}

void UGASPFoleySubsystem::LoadAssets(const AActor* Owner, const TArray<FSoftObjectPath>& AssetPaths)
{
	auto& OwnerHandles = AssetHandles.FindOrAdd(Owner);
	for (const auto& AssetPath : AssetPaths)
	{
		if (!OwnerHandles.Contains(AssetPath))
		{
			OwnerHandles.Add(AssetPath, UAssetManager::GetStreamableManager().RequestAsyncLoad(
				                 AssetPath, FStreamableDelegate()));
		}
	}
}

void UGASPFoleySubsystem::UnloadAssets(const AActor* Owner)
{
	AssetHandles.Remove(Owner);
}

bool UGASPFoleySubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// A dedicated server plays no effects
	return Super::ShouldCreateSubsystem(Outer) && !CastChecked<UWorld>(Outer)->IsNetMode(NM_DedicatedServer);
}

void UGASPFoleySubsystem::Deinitialize()
{
	AssetHandles.Empty();

	Super::Deinitialize();
}

UAudioComponent* UGASPFoleySubsystem::SpawnSound(const FGASPFootstepSoundSettings& Settings,
                                                 USceneComponent& AttachComponent, const FName SocketName,
                                                 const FGASPFoleyParams& Params)
{
	auto* Sound = Settings.Sound.Get();
	if (!Sound)
	{
		return nullptr;
	}

	// A one-shot rings out after the owner is destroyed, a loop has nobody left to stop it
	const bool bStopWithOwner{Sound->IsLooping()};
	return UGameplayStatics::SpawnSoundAttached(
		Sound, &AttachComponent, SocketName, FVector::ZeroVector, FRotator::ZeroRotator,
		EAttachLocation::KeepRelativeOffset, bStopWithOwner,
		Params.VolumeMultiplier * Settings.VolumeMultiplier, Params.PitchMultiplier * Settings.PitchMultiplier,
		0.f, Settings.SoundAttenuation, Settings.SoundConcurrency);
}

UDecalComponent* UGASPFoleySubsystem::SpawnDecal(const FGASPFootstepDecalSettings& Settings,
                                                 const FTransform& EffectTransform, const FName SocketName) const
{
	const FNameBuilder SocketNameBuilder{SocketName};
	const bool bLeft{SocketNameBuilder.ToView().EndsWith(TEXTVIEW("_l"), ESearchCase::IgnoreCase)};
	const auto FootRotation{bLeft ? Settings.FootLeftRotationOffset : Settings.FootRightRotationOffset};
	const FTransform DecalTransform{
		EffectTransform.GetRotation() * FQuat{FootRotation.Quaternion()}, EffectTransform.GetLocation(),
		EffectTransform.GetScale3D()
	};

	auto* Decal = UGameplayStatics::SpawnDecalAtLocation(
		GetWorld(), Settings.DecalMaterial.Get(), FVector{Settings.Size} * DecalTransform.GetScale3D(),
		DecalTransform.TransformPosition(FVector{Settings.LocationOffset}), DecalTransform.Rotator());
	if (Decal)
	{
		Decal->SetFadeOut(Settings.Duration, Settings.FadeOutDuration, false);
	}
	return Decal;
}

UNiagaraComponent* UGASPFoleySubsystem::SpawnParticles(const FGASPFoleyParticleSettings& Settings,
                                                       const FTransform& EffectTransform) const
{
	// Not pooled: the caller gets the component, and the pool could hand it to another effect meanwhile
	return UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(), Settings.ParticleSystem.Get(),
		EffectTransform.TransformPosition(FVector{Settings.LocationOffset}), EffectTransform.Rotator(),
		EffectTransform.GetScale3D(), true, true, ENCPoolMethod::None);
}
