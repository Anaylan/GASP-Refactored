#include "MovementSet/GASPMoverComponent.h"

#include "MotionWarpingComponent.h"
#include "MotionWarpingMoverAdapter.h"
#include "MoverPoseSearchTrajectoryPredictor.h"
#include "GASP.h"
#include "Actors/GASPCharacter.h"
#include "Components/PrimitiveComponent.h"
#include "MovementSet/Modes/MovementMode_Falling.h"
#include "DefaultMovementSet/Modes/FlyingMode.h"
#include "MovementSet/Modes/MovementMode_Sliding.h"
#include "MovementSet/Modes/MovementMode_Ragdolling.h"
#include "MovementSet/Modes/MovementMode_Walking.h"
#include "MovementSet/Modifiers/RagdollModifierLogic.h"
#include "Types/MovementTypes.h"
#include "Types/TagTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GASPMoverComponent)

UGASPMoverComponent::UGASPMoverComponent()
{
	SetIsReplicatedByDefault(true);
	bSyncInputsForSimProxy = true;

	PersistentSyncStateDataTypes.Add(FMoverDataPersistence(FGASPMoverSyncState::StaticStruct(), true));

	MovementModes.Reset();
	MovementModes.Add(DefaultModeNames::Walking,
	                  CreateDefaultSubobject<UMovementMode_Walking>(DefaultModeNames::Walking));
	MovementModes.Add(MovementModeNames::Sliding,
	                  CreateDefaultSubobject<UMovementMode_Sliding>(MovementModeNames::Sliding));
	MovementModes.Add(DefaultModeNames::Falling,
	                  CreateDefaultSubobject<UMovementMode_Falling>(DefaultModeNames::Falling));
	MovementModes.Add(DefaultModeNames::Flying, CreateDefaultSubobject<UFlyingMode>(DefaultModeNames::Flying));
	MovementModes.Add(MovementModeNames::Ragdolling,
	                  CreateDefaultSubobject<UMovementMode_Ragdolling>(MovementModeNames::Ragdolling));
	MovementModes.Add(UNullMovementMode::NullModeName,
	                  CreateDefaultSubobject<UNullMovementMode>(UNullMovementMode::NullModeName));
}

void UGASPMoverComponent::InitializeComponent()
{
	Super::InitializeComponent();

	TrajectoryPredictor = NewObject<UMoverTrajectoryPredictor>(this);
	TrajectoryPredictor->Setup(this);

	// Only motion warping needs an AGASPCharacter.
	const auto* Character{Cast<AGASPCharacter>(GetOwner())};
	if (!Character)
	{
		UE_LOG(LogGASP, Error, TEXT("%s: owner %s is not an AGASPCharacter; motion warping is disabled"),
		       *GetName(), *GetNameSafe(GetOwner()));
		return;
	}

	auto* WarpingComponent{Character->GetMotionWarpingComponent()};
	if (!WarpingComponent)
	{
		UE_LOG(LogGASP, Error, TEXT("%s: %s has no MotionWarpingComponent; motion warping is disabled"),
		       *GetName(), *Character->GetName());
		return;
	}

	MotionWarpingMoverAdapter = WarpingComponent->CreateOwnerAdapter<UMotionWarpingMoverAdapter>();
	MotionWarpingMoverAdapter->SetMoverComp(this);
}

void UGASPMoverComponent::BeginPlay()
{
	Super::BeginPlay();

	RegisterModifier<URagdollModifierLogic>();

	OnMovementModeChanged.AddUniqueDynamic(this, &ThisClass::HandleMovementModeChanged);
}

void UGASPMoverComponent::InitCollisionParams(FCollisionQueryParams& OutParams,
                                              FCollisionResponseParams& OutResponseParam) const
{
	if (const auto* PrimitiveComponent = GetMovementBase())
	{
		PrimitiveComponent->InitSweepCollisionParams(OutParams, OutResponseParam);
	}
}

FGameplayTag UGASPMoverComponent::GetRotationMode() const
{
	if (const auto* State{GetSyncState().SyncStateCollection.FindDataByType<FGASPMoverSyncState>()})
	{
		return State->RotationMode;
	}
	return RotationMode;
}

FGameplayTag UGASPMoverComponent::GetStanceMode() const
{
	if (const auto* State{GetSyncState().SyncStateCollection.FindDataByType<FGASPMoverSyncState>()})
	{
		return State->Stance;
	}
	return Stance;
}

FGameplayTag UGASPMoverComponent::GetGait() const
{
	if (const auto* State{GetSyncState().SyncStateCollection.FindDataByType<FGASPMoverSyncState>()})
	{
		return State->Gait;
	}
	return Gait;
}

FGameplayTag UGASPMoverComponent::GetLocomotionMode() const
{
	const auto MovementMode = GetActiveMode_Mutable();
	return IGASPMovementInterface::GetAssociatedTagSafe(MovementMode);
}

bool UGASPMoverComponent::IsRagdolling() const
{
	return HasGameplayTag(MovementModeTags::Ragdoll, true);
}

void UGASPMoverComponent::OnPostSimulate(const FMoverTimeStep& TimeStep, const FMoverTickStartData& StartingData,
                                         OUT FMoverTickEndData& EndingData)
{
	Super::OnPostSimulate(TimeStep, StartingData, EndingData);

	// Component fields are not rolled back, so read this tick's input.
	if (const auto* CharacterInputs{StartingData.InputCmd.InputCollection.FindDataByType<FGASPMoverInputs>()})
	{
		auto& SyncState{EndingData.SyncState.SyncStateCollection.FindOrAddMutableDataByType<FGASPMoverSyncState>()};

		if (CharacterInputs->Gait.IsValid())
		{
			SyncState.Gait = CharacterInputs->Gait;
		}
		if (CharacterInputs->RotationMode.IsValid())
		{
			SyncState.RotationMode = CharacterInputs->RotationMode;
		}
		if (CharacterInputs->Stance.IsValid())
		{
			SyncState.Stance = CharacterInputs->Stance;
		}
	}
}

void UGASPMoverComponent::OnMoverPreSimulationTick(const FMoverTimeStep& TimeStep,
                                                   const FMoverInputCmdContext& InputCmd)
{
	const auto* CharacterInputs{InputCmd.InputCollection.FindDataByType<FGASPMoverInputs>()};

	const bool bWantsRagdoll{GetNextMovementModeName() == MovementModeNames::Ragdolling};
	const bool bHasRagdollModifier{FindInstancedMovementModifierByLogicClass<URagdollModifierLogic>() != nullptr};

	// Stance is frozen while the ragdoll owns the capsule.
	if (!bWantsRagdoll && !bHasRagdollModifier && CharacterInputs)
	{
		if (CharacterInputs->Stance == StanceTags::Crouching)
		{
			Crouch();
		}
		else
		{
			UnCrouch();
		}
	}

	// Queues the stance modifier, must stay ahead of the ragdoll one.
	Super::OnMoverPreSimulationTick(TimeStep, InputCmd);

	if (bWantsRagdoll && !bHasRagdollModifier)
	{
		QueueInstancedMovementModifier(FQueueInstancedMovementModifierParams(URagdollModifierLogic::StaticClass()));
	}
	else if (!bWantsRagdoll && bHasRagdollModifier)
	{
		// By tag: a modifier from a correction has no handle.
		CancelFeaturesWithTag(MovementModeTags::Ragdoll, true);
	}
}

void UGASPMoverComponent::OnMoverPostFinalize(const FMoverSyncState& SyncState, const FMoverAuxStateContext& AuxState)
{
	const auto OldStance{Stance};
	const auto OldGait{Gait};
	const auto OldRotationMode{RotationMode};

	if (const auto* CharacterSyncState = SyncState.SyncStateCollection.FindDataByType<FGASPMoverSyncState>())
	{
		Stance = CharacterSyncState->Stance;
		Gait = CharacterSyncState->Gait;
		RotationMode = CharacterSyncState->RotationMode;
	}

	Super::OnMoverPostFinalize(SyncState, AuxState);

	// Broadcast only after all fields are updated.
	if (OldGait != Gait)
	{
		GaitChanged.Broadcast(OldGait, Gait);
	}
	if (OldRotationMode != RotationMode)
	{
		RotationModeChanged.Broadcast(OldRotationMode, RotationMode);
	}
	if (OldStance != Stance)
	{
		StanceModeChanged.Broadcast(OldStance, Stance);
	}
}

void UGASPMoverComponent::HandleMovementModeChanged(const FName& PreviousMovementModeName,
                                                    const FName& NewMovementModeName)
{
	if (PreviousMovementModeName != NewMovementModeName)
	{
		const auto PrevLocomotionModeTag{
			IGASPMovementInterface::GetAssociatedTagSafe(FindMovementModeByName(PreviousMovementModeName))
		};
		const auto NextLocomotionModeTag{
			IGASPMovementInterface::GetAssociatedTagSafe(FindMovementModeByName(NewMovementModeName))
		};

		LocomotionModeChanged.Broadcast(PrevLocomotionModeTag, NextLocomotionModeTag);
	}
}
