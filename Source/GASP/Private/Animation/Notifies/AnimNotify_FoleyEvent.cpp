#include "Animation/Notifies/AnimNotify_FoleyEvent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Interfaces/GASPFoleyAudioBankInterface.h"
#include "Interfaces/GASPFoleyInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Types/TagTypes.h"
#include "VisualLogger/VisualLogger.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotify_FoleyEvent)

namespace FoleyVars
{
	bool bDrawDebug{false};
	FAutoConsoleVariableRef EnabledDebugFoleyStruct(
		TEXT("gasp.DrawVisLogShapesForFoleySounds.enabled"), bDrawDebug, TEXT("enabled debug for foley"), ECVF_Default);
}

UAnimNotify_FoleyEvent::UAnimNotify_FoleyEvent()
{
	const TArray<FGameplayTag> MovementTagsList = {
		FoleyTags::Run,
		FoleyTags::RunBackwds,
		FoleyTags::RunStrafe,
		FoleyTags::Scuff,
		FoleyTags::ScuffPivot,
		FoleyTags::Walk,
		FoleyTags::WalkBackwds
	};

	MovementTags = FGameplayTagContainer::CreateFromArray(MovementTagsList);
}

void UAnimNotify_FoleyEvent::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                    const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	auto* Owner = MeshComp->GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	// A dedicated server plays no effects
	const auto* World = MeshComp->GetWorld();
	if (!World || World->IsNetMode(NM_DedicatedServer) || !CanPlayFootstepEffects(Owner))
	{
		return;
	}

#if WITH_EDITOR && ALLOW_CONSOLE
	DrawDebug(*MeshComp);
#endif

	const auto Surface{FindSurface(*MeshComp)};
	if (!Surface.IsSet() && !bSpawnInAir)
	{
		return;
	}

	FGASPFoleyParams Params;
	Params.bSpawnSound = bSpawnSound;
	// In the air there is nothing to put a decal on
	Params.bSpawnDecal = bSpawnDecal && Surface.IsSet();
	Params.bSpawnParticleSystem = bSpawnParticleSystem;
	Params.VolumeMultiplier = VolumeMultiplier;
	Params.PitchMultiplier = PitchMultiplier;

	TArray<UObject*> FoleyPlayers;
	if (Owner->Implements<UGASPFoleyInterface>())
	{
		FoleyPlayers.Add(Owner);
	}
	FoleyPlayers.Append(Owner->GetComponentsByInterface(UGASPFoleyInterface::StaticClass()));

	for (auto* FoleyPlayer : FoleyPlayers)
	{
		IGASPFoleyInterface::Execute_PlayFoley(FoleyPlayer, Event, MeshComp, SocketName,
		                                       Surface.Get(SurfaceType_Default), Params);
	}
}

TOptional<EPhysicalSurface> UAnimNotify_FoleyEvent::FindSurface(const USkeletalMeshComponent& MeshComp) const
{
	const auto SocketLocation{MeshComp.GetSocketLocation(SocketName)};
	FCollisionQueryParams QueryParams{__FUNCTION__, true, MeshComp.GetOwner()};
	QueryParams.bReturnPhysicalMaterial = true;

	FHitResult Hit;
	if (!MeshComp.GetWorld()->LineTraceSingleByChannel(
		Hit, SocketLocation, SocketLocation - FVector::ZAxisVector * TraceLength, ECC_Visibility, QueryParams))
	{
		return {};
	}
	return UGameplayStatics::GetSurfaceType(Hit);
}

#if WITH_EDITOR && ALLOW_CONSOLE
void UAnimNotify_FoleyEvent::DrawDebug(const USkeletalMeshComponent& MeshComp) const
{
	if (FoleyVars::bDrawDebug)
	{
		const auto SocketLocation{MeshComp.GetSocketLocation(SocketName)};
		UE_VLOG_SPHERE(MeshComp.GetOwner(), FName(TEXT("VisLogFoley")), Warning, SocketLocation, 5.f,
		               VisLogDebugColor.ToFColor(true), TEXT("%s"), *VisLogDebugText);
		DrawDebugSphere(MeshComp.GetWorld(), SocketLocation, 10.f, 12, VisLogDebugColor.ToFColor(true), false, 4.f);
	}
}
#endif

FString UAnimNotify_FoleyEvent::GetNotifyName_Implementation() const
{
	const auto TagName = Event.ToString();
	FString RightPart;
	TagName.Split(TEXT("."), nullptr, &RightPart, ESearchCase::IgnoreCase, ESearchDir::FromEnd);

	return FString::Printf(TEXT("FoleyEvent: %s"), RightPart.IsEmpty() ? *TagName : *RightPart);
}

bool UAnimNotify_FoleyEvent::CanPlayFootstepEffects(AActor* Owner) const
{
	if (MovementTags.HasTag(Event) && Owner->Implements<UGASPFoleyAudioBankInterface>())
	{
		return IGASPFoleyAudioBankInterface::Execute_CanPlayFootstepEffects(Owner);
	}

	return true;
}
