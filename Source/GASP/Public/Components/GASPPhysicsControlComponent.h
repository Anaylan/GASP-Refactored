#pragma once

#include "PhysicsControlComponent.h"
#include "Types/StructTypes.h"
#include "GASPPhysicsControlComponent.generated.h"

// Creates controls from PhysicsControlAsset and applies the profile set by gasp.physics.profile.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class GASP_API UGASPPhysicsControlComponent : public UPhysicsControlComponent
{
	GENERATED_BODY()

public:
	UGASPPhysicsControlComponent();

	// In asset order.
	UFUNCTION(BlueprintPure, Category = "GASP|Physics")
	TArray<FName> GetProfileNames() const;

	UFUNCTION(BlueprintPure, Category = "GASP|Physics")
	FName GetProfileName(int32 Index) const;

	// Also switches ragdoll self-collision and constraint profiles.
	UFUNCTION(BlueprintCallable, Category = "GASP|Physics")
	void ApplyProfile(FName ProfileName);

	// Profile set by gasp.physics.profile.
	UFUNCTION(BlueprintCallable, Category = "GASP|Physics")
	void ApplySelectedProfile();

	UFUNCTION(BlueprintPure, Category = "GASP|Physics")
	FName GetAppliedProfileName() const { return AppliedProfileName; }

	// Limbs that must not pass through each other in ragdoll, one group per limb.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ragdolling")
	TArray<FGASPBodyGroup> RagdollSelfCollisionGroups;

	static const FName RagdollProfileName;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	USkeletalMeshComponent* GetSkeletalMesh() const;
	void SelectProfile(int32 Index);
	void SetRagdollSelfCollision(USkeletalMeshComponent& Mesh, bool bEnabled) const;

	FName SelectedProfileName{NAME_None};
	FName AppliedProfileName{NAME_None};
	FDelegateHandle ProfileIndexChangedHandle;
};
