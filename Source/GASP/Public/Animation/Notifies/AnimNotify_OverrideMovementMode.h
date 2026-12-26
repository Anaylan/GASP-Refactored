// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "MovementSet/Modes/MovementMode_Falling.h"
#include "AnimNotify_OverrideMovementMode.generated.h"

/**
 * 
 */
UCLASS()
class GASP_API UAnimNotify_OverrideMovementMode : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	                         const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                       const FAnimNotifyEventReference& EventReference) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName OverrideMovementMode{DefaultModeNames::Flying};

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName EndingMovementMode{DefaultModeNames::Flying};
};
