#pragma once

#include "DefaultMovementSet/Modes/SmoothWalkingMode.h"
#include "MovementSet/GASPMovementInterface.h"
#include "Types/TagTypes.h"
#include "MovementMode_Sliding.generated.h"

namespace MovementModeNames
{
	const FName Sliding{TEXT("Sliding")};
}

UCLASS(Blueprintable, BlueprintType)
class GASP_API UMovementMode_Sliding : public USmoothWalkingMode, public IGASPMovementInterface
{
	GENERATED_BODY()

public:
	UMovementMode_Sliding(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual FGameplayTag GetAssociatedTag_Implementation() const override { return MovementModeTags::Slide; }
	virtual void GenerateWalkMove_Implementation(FMoverTickStartData& StartState, float DeltaSeconds,
												 const FMoverSimContext& SimContext, const FVector& DesiredVelocity,
												 const FQuat& DesiredFacing, const FQuat& CurrentFacing,
												 FVector& InOutAngularVelocityDegrees, FVector& InOutVelocity) override;
	virtual void Activate(const FMoverEventContext& Context, FName PrevModeName, const FMoverSimContext& SimContext,
						  const FMoverTickStartData& StartState, FMoverSyncState* OutSyncState,
						  FMoverAuxStateContext* OutAuxState) override;

private:
	UPROPERTY(EditDefaultsOnly, Category="Default")
	uint8 InitialBoost : 1{false};

public:
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float InitialBoostTime{.2f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float InitialBoostSpeed{800.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float InitialBoostAcceleration{2000.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float AfterBoostAcceleration{300.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float SteepSlopeAngle{40.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float ShallowSlopeAngle{10.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float SteepSlopeSpeed{800.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float ShallowSlopeSpeed{500.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float FlatGroundSpeed{100.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float SteepSlopeDeceleration{2000.f};

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Blueprint Overrides (Change These)")
	float FlatGroundDeceleration{500.f};
};
