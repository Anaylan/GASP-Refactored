#pragma once

#include "MovementModifierLogic.h"
#include "RagdollModifierLogic.generated.h"

class UMoverComponent;

// Shrinks the capsule while ragdolling and restores it afterwards.
UCLASS()
class GASP_API URagdollModifierLogic : public UMovementModifierLogic
{
	GENERATED_BODY()

public:
	virtual void GetGameplayTags(const FMovementModifierInstancedData& InstanceData,
	                             FGameplayTagContainer& InOutTags) const override;

	virtual void OnActivated(const FInstancedMovementModifierActivatedParams& Params) override;
	virtual void OnDeactivated(const FInstancedMovementModifierDeactivatedParams& Params) override;

private:
	void AdjustCapsule(UMoverComponent* MoverComp, float NewHalfHeight, float NewEyeHeight, bool bStateApplied) const;
};
