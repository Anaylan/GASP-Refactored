#include "MovementSet/Modifiers/RagdollModifierLogic.h"

#include "Components/CapsuleComponent.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "DefaultMovementSet/MovementModifiers/InstancedStanceModifier.h"
#include "DefaultMovementSet/Settings/StanceSettings.h"
#include "GameFramework/Pawn.h"
#include "MoveLibrary/MovementUtils.h"
#include "MoverComponent.h"
#include "MovementSet/Settings/RagdollSettings.h"
#include "Types/TagTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RagdollModifierLogic)

void URagdollModifierLogic::GetGameplayTags(const FMovementModifierInstancedData& InstanceData,
                                            FGameplayTagContainer& InOutTags) const
{
	InOutTags.AddTag(MovementModeTags::Ragdoll);
}

void URagdollModifierLogic::OnActivated(const FInstancedMovementModifierActivatedParams& Params)
{
	auto* MoverComp{Cast<UMoverComponent>(Params.SimContext.SimulationOwner)};
	if (const auto* Settings{MoverComp ? MoverComp->FindSharedSettings<URagdollSettings>() : nullptr})
	{
		AdjustCapsule(MoverComp, Settings->CapsuleHalfHeight, Settings->CapsuleEyeHeight,
		              Params.Reason == EMovementModifierActivationReason::StateApplied);
	}
}

void URagdollModifierLogic::OnDeactivated(const FInstancedMovementModifierDeactivatedParams& Params)
{
	auto* MoverComp{Cast<UMoverComponent>(Params.SimContext.SimulationOwner)};
	if (!MoverComp)
	{
		return;
	}

	const bool bStateApplied{Params.Reason == EMovementModifierDeactivationReason::StateApplied};

	// Still crouched: restore the crouched size.
	const auto* StanceSettings{MoverComp->FindSharedSettings<UStanceSettings>()};
	if (StanceSettings && Params.SyncState.InstancedMovementModifiers.FindActiveModifierByLogicClass(
		UStanceModifierLogic::StaticClass()))
	{
		AdjustCapsule(MoverComp, StanceSettings->CrouchHalfHeight, StanceSettings->CrouchedEyeHeight, bStateApplied);
		return;
	}

	const auto* OriginalCapsule{UMovementUtils::GetOriginalComponentType<UCapsuleComponent>(MoverComp->GetOwner())};
	const auto* OriginalPawn{Cast<APawn>(MoverComp->GetOwner()->GetClass()->GetDefaultObject())};
	if (OriginalCapsule && OriginalPawn)
	{
		AdjustCapsule(MoverComp, OriginalCapsule->GetUnscaledCapsuleHalfHeight(), OriginalPawn->BaseEyeHeight,
		              bStateApplied);
	}
}

// See UStanceModifierLogic::AdjustCapsule.
void URagdollModifierLogic::AdjustCapsule(UMoverComponent* MoverComp, const float NewHalfHeight,
                                          const float NewEyeHeight, const bool bStateApplied) const
{
	auto* Capsule{Cast<UCapsuleComponent>(MoverComp->GetUpdatedComponent())};
	if (!Capsule)
	{
		return;
	}

	if (auto* Pawn{Cast<APawn>(MoverComp->GetOwner())})
	{
		Pawn->BaseEyeHeight = NewEyeHeight;
	}

	const float HeightDelta{NewHalfHeight - Capsule->GetUnscaledCapsuleHalfHeight()};
	if (FMath::IsNearlyZero(HeightDelta))
	{
		return;
	}

	Capsule->SetCapsuleSize(Capsule->GetUnscaledCapsuleRadius(), NewHalfHeight, false);

	// Replicated state already has the right location.
	if (!bStateApplied)
	{
		auto TeleportEffect{MakeShared<FTeleportEffect>()};
		TeleportEffect->TargetLocation = MoverComp->GetUpdatedComponentTransform().GetLocation() +
			MoverComp->GetUpDirection() * HeightDelta;
		MoverComp->QueueInstantMovementEffect(FQueueInstantMovementEffectParams(TeleportEffect));
	}

	auto VisualTransform{MoverComp->GetBaseVisualComponentTransform()};
	VisualTransform.AddToTranslation(FVector::DownVector * HeightDelta);
	MoverComp->SetBaseVisualComponentTransform(VisualTransform);

	// A teleport on a proxy would shift the ragdoll.
	if (auto* Visual{MoverComp->GetPrimaryVisualComponent()})
	{
		Visual->SetRelativeLocation(VisualTransform.GetLocation(), false, nullptr,
		                            MoverComp->GetOwnerRole() == ROLE_SimulatedProxy
			                            ? ETeleportType::None
			                            : ETeleportType::TeleportPhysics);
	}
}
