#pragma once

#include "MovementMode.h"
#include "UObject/Object.h"
#include "RagdollSettings.generated.h"

// Capsule shape while ragdolling, applied by URagdollModifierLogic.
UCLASS()
class GASP_API URagdollSettings : public UObject, public IMovementSettingsInterface
{
	GENERATED_BODY()

public:
	// Capsule half height while ragdolling.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ragdoll", meta = (ClampMin = "0", UIMin = "0", ForceUnits = "cm"))
	float CapsuleHalfHeight = 34.f;

	// Eye height while ragdolling.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ragdoll", meta = (ClampMin = "0", UIMin = "0", ForceUnits = "cm"))
	float CapsuleEyeHeight = 34.f;

	virtual FString GetDisplayName() const override { return GetName(); }
};
