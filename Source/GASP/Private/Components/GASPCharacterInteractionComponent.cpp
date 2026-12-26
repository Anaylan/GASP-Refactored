#include "Components/GASPCharacterInteractionComponent.h"

#include "MoverComponent.h"
#include "Actors/GASPCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/Skeleton.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Interfaces/GASPInteractionInterface.h"
#include "MoveLibrary/PlayMoverMontageCallbackProxy.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchInteractionAsset.h"
#include "PoseSearch/PoseSearchInteractionLibrary.h"
#include "PoseSearch/PoseSearchLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GASPCharacterInteractionComponent)

namespace
{
	// Node name in the participants' anim graphs.
	static const FName PoseHistoryName{TEXTVIEW("PoseHistory")};
	
	bool IsInteractionSlotBusy(const UAnimInstance* AnimInstance)
	{
		return AnimInstance && AnimInstance->IsSlotActive(FAnimSlotGroup::DefaultSlotName);
	}
}

UGASPCharacterInteractionComponent::UGASPCharacterInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// Needed for RPCs.
	SetIsReplicatedByDefault(true);
}

void UGASPCharacterInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	CharacterOwner = Cast<AGASPCharacter>(GetOwner());
}

void UGASPCharacterInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FinishInteraction();

	Super::EndPlay(EndPlayReason);
}

void UGASPCharacterInteractionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	Params.Condition = COND_None;
	Params.RepNotifyCondition = REPNOTIFY_OnChanged;

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, InteractionReps, Params);
}

void UGASPCharacterInteractionComponent::OnMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	FinishInteraction();
}

void UGASPCharacterInteractionComponent::FinishInteraction()
{
	auto* Mesh{CharacterOwner.IsValid() ? CharacterOwner->GetMesh() : nullptr};
	auto* Capsule{CharacterOwner.IsValid() ? CharacterOwner->GetCapsuleComponent() : nullptr};

	for (auto It = Participants.CreateIterator(); It; ++It)
	{
		if (auto Participant{*It})
		{
			if (auto* ParticipantInteraction{Participant->FindComponentByClass<UGASPCharacterInteractionComponent>()})
			{
				ParticipantInteraction->InteractionResult = {};
			}

			if (Mesh)
			{
				Mesh->RemoveTickPrerequisiteComponent(Participant->GetMesh());
			}
			if (Capsule)
			{
				Capsule->ClearMoveIgnoreComponents();
				Participant->GetCapsuleComponent()->ClearMoveIgnoreComponents();
			}
		}
		It.RemoveCurrent();
	}
}

UAnimInstance* UGASPCharacterInteractionComponent::GetAnimContext(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return nullptr;
	}

	if (Actor->Implements<UGASPInteractionInterface>())
	{
		return IGASPInteractionInterface::Execute_GetInteractionAnimContext(Actor);
	}

	const auto* Mesh{Actor->FindComponentByClass<USkeletalMeshComponent>()};
	return Mesh ? Mesh->GetAnimInstance() : nullptr;
}

bool UGASPCharacterInteractionComponent::RunInteractionSearch(const UPoseSearchDatabase* Database,
                                                              const TArray<FName>& InitiatorRoles,
                                                              const TArray<FName>& TargetRoles,
                                                              const TArray<AActor*>& Candidates,
                                                              TArray<FGASPInteractionRep>& OutReps) const
{
	// Comes from the client.
	if (!IsValid(Database))
	{
		return false;
	}

	auto* AnimInstance{GetAnimContext(GetOwner())};
	if (!AnimInstance || IsInteractionSlotBusy(AnimInstance))
	{
		return false;
	}

	if (Candidates.IsEmpty())
	{
		return false;
	}

	FPoseSearchMotionMatchMultiQuery Query;
	Query.Database = Database;
	Query.AnimContextsRoles.Add({AnimInstance, InitiatorRoles});

	for (const auto* Candidate : Candidates)
	{
		if (!Candidate)
		{
			continue;
		}

		auto* CandidateAnimInstance{GetAnimContext(Candidate)};
		if (IsInteractionSlotBusy(CandidateAnimInstance))
		{
			continue;
		}

		Query.AnimContextsRoles.Add({CandidateAnimInstance, TargetRoles});
	}

	TArray<FPoseSearchBlueprintResult> Results;
	UPoseSearchInteractionLibrary::MotionMatchMulti({Query}, PoseHistoryName, {}, Results);

	OutReps.Reserve(Results.Num());
	for (auto It = Results.CreateConstIterator(); It; ++It)
	{
		auto* Actor{const_cast<AActor*>(UPoseSearchLibrary::GetActor(*It))};
		if (!Actor)
		{
			continue;
		}

		auto& Rep{OutReps.AddDefaulted_GetRef()};
		Rep.Actor = Actor;
		Rep.Result = *It;
	}

	return !OutReps.IsEmpty();
}

void UGASPCharacterInteractionComponent::Server_StartMotionMatchedInteraction_Implementation(UPoseSearchDatabase* Database,
                                                                                             const TArray<FName>& InitiatorRoles,
                                                                                             const TArray<FName>& TargetRoles,
                                                                                             const TArray<AActor*>& Candidates)
{
	TArray<FGASPInteractionRep> Reps;
	if (!RunInteractionSearch(Database, InitiatorRoles, TargetRoles, Candidates, Reps))
	{
		return;
	}

	StartInteraction(Reps);
}

void UGASPCharacterInteractionComponent::StartInteraction(const TArray<FGASPInteractionRep>& Reps)
{
	InteractionReps = Reps;

	// AnimContexts are not replicated, PerformInteraction rebuilds them.
	for (auto& [Actor, Result] : InteractionReps)
	{
		Result.AnimContexts.Empty();
	}

	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, InteractionReps, this);

	PerformInteraction();
}

void UGASPCharacterInteractionComponent::OnRep_InteractionReps()
{
	PerformInteraction();
}

TArray<TObjectPtr<const UObject>> UGASPCharacterInteractionComponent::MakeAnimContexts(
	TArrayView<const FGASPInteractionRep> Reps)
{
	int32 NumRoles{0};
	for (const auto& [Actor, Result] : Reps)
	{
		NumRoles = FMath::Max(NumRoles, Result.RoleIndex + 1);
	}

	TArray<TObjectPtr<const UObject>> AnimContexts;
	if (NumRoles <= 0)
	{
		return AnimContexts;
	}

	AnimContexts.SetNum(NumRoles);
	for (const auto& Rep : Reps)
	{
		if (AnimContexts.IsValidIndex(Rep.Result.RoleIndex))
		{
			AnimContexts[Rep.Result.RoleIndex] = GetAnimContext(Rep.Actor.Get());
		}
	}

	return AnimContexts;
}

void UGASPCharacterInteractionComponent::PerformInteraction_Implementation()
{
	if (!CharacterOwner.IsValid())
	{
		return;
	}

	const auto AnimContexts{MakeAnimContexts(InteractionReps)};

	TArray<TObjectPtr<AGASPCharacter>> NewParticipants;
	for (const auto& Rep : InteractionReps)
	{
		auto* Pawn{Cast<AGASPCharacter>(Rep.Actor.Get())};
		if (!Pawn)
		{
			continue;
		}

		if (const auto* InteractionAsset{Cast<UPoseSearchInteractionAsset>(Rep.Result.SelectedAnim)})
		{
			auto MontageToPlay{Cast<UAnimMontage>(InteractionAsset->GetAnimationAsset(Rep.Result.Role))};

			UPlayMoverMontageCallbackProxy::CreateProxyObjectForPlayMoverMontage(
				Pawn->FindComponentByClass<UMoverComponent>(), MontageToPlay, 1.f, Rep.Result.SelectedTime);

			if (auto* PawnAnimInstance{GetAnimContext(Pawn)})
			{
				FOnMontageEnded EndedDelegate;
				EndedDelegate.BindUObject(this, &ThisClass::OnMontageEnded);
				PawnAnimInstance->Montage_SetEndDelegate(EndedDelegate, MontageToPlay);

				FOnMontageBlendingOutStarted BlendOutDelegate;
				BlendOutDelegate.BindUObject(this, &ThisClass::OnMontageEnded);
				
				PawnAnimInstance->Montage_SetBlendingOutDelegate(BlendOutDelegate, MontageToPlay);
			}

			// InteractionReps come without AnimContexts.
			FPoseSearchBlueprintResult Stored{Rep.Result};
			Stored.AnimContexts = AnimContexts;

			if (auto* PawnInteraction{Pawn->FindComponentByClass<UGASPCharacterInteractionComponent>()})
			{
				PawnInteraction->InteractionResult = Stored;
			}

			NewParticipants.Emplace(Pawn);
		}

		if (CharacterOwner != Pawn)
		{
			auto PawnMesh{Pawn->GetMesh()};
			CharacterOwner->GetMesh()->AddTickPrerequisiteComponent(PawnMesh);

			CharacterOwner->GetCapsuleComponent()->IgnoreComponentWhenMoving(Pawn->GetCapsuleComponent(), true);
			Pawn->GetCapsuleComponent()->IgnoreComponentWhenMoving(CharacterOwner->GetCapsuleComponent(), true);
		}
	}

	Participants.Append(MoveTemp(NewParticipants));
}

void UGASPCharacterInteractionComponent::StartMotionMatchedInteraction(UPoseSearchDatabase* Database,
                                                                       const TArray<FName>& InitiatorRoles,
                                                                       const TArray<FName>& TargetRoles,
                                                                       const TArray<AActor*>& Candidates)
{
	// On the server this RPC runs locally.
	Server_StartMotionMatchedInteraction(Database, InitiatorRoles, TargetRoles, Candidates);
}
