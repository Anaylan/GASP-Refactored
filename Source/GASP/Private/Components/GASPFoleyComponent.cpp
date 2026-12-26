// Copyright Aleksandr "Anaylan" Skobelev.

#include "Components/GASPFoleyComponent.h"

#include "GASP.h"
#include "NiagaraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Foley/GASPFoleyLibrary.h"
#include "Foley/GASPFoleySubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GASPFoleyComponent)

UGASPFoleyComponent::UGASPFoleyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UGASPFoleyComponent::OnRegister()
{
	Super::OnRegister();

	// Seamless travel registers a kept actor in the new world without another BeginPlay
	if (HasBegunPlay())
	{
		LoadLibraries();
	}
}

void UGASPFoleyComponent::BeginPlay()
{
	Super::BeginPlay();

	LoadLibraries();
}

void UGASPFoleyComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const auto& ActiveComponent : ActiveAudioComponents)
	{
		// Set for loops only, a one-shot rings out
		auto* AudioComponent = ActiveComponent.Get();
		if (AudioComponent && AudioComponent->bStopWhenOwnerDestroyed)
		{
			AudioComponent->Stop();
		}
	}
	ActiveAudioComponents.Empty();

	for (const auto& ActiveComponent : ActiveNiagaraComponents)
	{
		// Emits nothing new, the particles already there live out their time
		if (auto* NiagaraComponent = ActiveComponent.Get())
		{
			NiagaraComponent->Deactivate();
		}
	}
	ActiveNiagaraComponents.Empty();

	// Release the effects loaded for the owner
	if (const auto* World = GetWorld())
	{
		if (auto* FoleySubsystem = World->GetSubsystem<UGASPFoleySubsystem>())
		{
			FoleySubsystem->UnloadAssets(GetOwner());
		}
	}

	Super::EndPlay(EndPlayReason);
}

TArray<FGASPFoleyOut> UGASPFoleyComponent::PlayFoley_Implementation(const FGameplayTag Event,
                                                                    USceneComponent* AttachComponent,
                                                                    const FName SocketName,
                                                                    const EPhysicalSurface Surface,
                                                                    const FGASPFoleyParams& Params)
{
	if (!IsValid(AttachComponent))
	{
		UE_LOG(LogGASP, Warning, TEXT("%s: foley needs a valid component to attach to"), *GetPathName());
		return {};
	}

	auto* FoleySubsystem = UWorld::GetSubsystem<UGASPFoleySubsystem>(GetWorld());
	if (!FoleySubsystem)
	{
		return {};
	}

	auto Effects{
		FoleySubsystem->PlayEvent(*GetOwner(), Event, GetLibraries(), *AttachComponent, SocketName, Surface, Params)
	};
	for (const auto& Effect : Effects)
	{
		ActiveAudioComponents.Add(Effect.AudioComponent);
		ActiveNiagaraComponents.Add(Effect.NiagaraComponent);
	}

	// Drops the parts that did not spawn and the effects that have finished, those destroy their components
	const auto IsGone = [](const auto& Component) { return !Component.IsValid(); };
	ActiveAudioComponents.RemoveAll(IsGone);
	ActiveNiagaraComponents.RemoveAll(IsGone);

	return Effects;
}

void UGASPFoleyComponent::SetLibraries(const TArray<UGASPFoleyLibrary*>& NewLibraries)
{
	CurrentLibraries = NewLibraries;

	// Before play starts there is nothing to load yet, BeginPlay does it
	if (HasBegunPlay())
	{
		LoadLibraries();
	}
}

const TArray<TObjectPtr<UGASPFoleyLibrary>>& UGASPFoleyComponent::GetLibraries() const
{
	return CurrentLibraries.IsEmpty() ? Libraries : CurrentLibraries;
}

void UGASPFoleyComponent::LoadLibraries() const
{
	auto* FoleySubsystem = UWorld::GetSubsystem<UGASPFoleySubsystem>(GetWorld());
	if (!FoleySubsystem)
	{
		return;
	}

	for (const auto& Library : GetLibraries())
	{
		if (Library)
		{
			FoleySubsystem->LoadAssets(GetOwner(), Library->GetAssetPaths());
		}
	}
}
