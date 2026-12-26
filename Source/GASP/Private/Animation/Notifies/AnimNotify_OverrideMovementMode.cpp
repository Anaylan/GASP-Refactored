// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/Notifies/AnimNotify_OverrideMovementMode.h"

#include "MoverComponent.h"

void UAnimNotify_OverrideMovementMode::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                   float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	const auto Owner{MeshComp->GetOwner()};
	if (!Owner)
	{
		return;
	}

	if (auto MoverComp{Owner->FindComponentByClass<UMoverComponent>()})
	{
		MoverComp->QueueNextMode(OverrideMovementMode);
	}
}

void UAnimNotify_OverrideMovementMode::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	const auto Owner{MeshComp->GetOwner()};
	if (!Owner)
	{
		return;
	}

	if (auto MoverComp{Owner->FindComponentByClass<UMoverComponent>()})
	{
		MoverComp->QueueNextMode(EndingMovementMode);
	}
}
