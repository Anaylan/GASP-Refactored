#pragma once

#include "Components/ActorComponent.h"
#include "Interaction/GASPInteractionTypes.h"
#include "GASPCharacterInteractionComponent.generated.h"

class AGASPCharacter;
class UAnimInstance;
class UAnimMontage;
class UPoseSearchDatabase;

UCLASS(ClassGroup = (Custom), Experimental, meta = (BlueprintSpawnableComponent))
class GASP_API UGASPCharacterInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGASPCharacterInteractionComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// Runs on the server, an owning client forwards the request.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void StartMotionMatchedInteraction(UPoseSearchDatabase* Database, const TArray<FName>& InitiatorRoles,
	                                   const TArray<FName>& TargetRoles, const TArray<AActor*>& Candidates);

	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	void PerformInteraction();

	// Call on the server: replicates Reps and plays them locally.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void StartInteraction(const TArray<FGASPInteractionRep>& Reps);

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void OnRep_InteractionReps();

	UFUNCTION(Reliable, Server, Category = "Interaction")
	void Server_StartMotionMatchedInteraction(UPoseSearchDatabase* Database, const TArray<FName>& InitiatorRoles,
	                                          const TArray<FName>& TargetRoles, const TArray<AActor*>& Candidates);

	// Via IGASPInteractionInterface, else from the first skeletal mesh.
	static UAnimInstance* GetAnimContext(const AActor* Actor);

	UPROPERTY(BlueprintReadOnly, Category = "Interaction",
		ReplicatedUsing = OnRep_InteractionReps, Transient)
	TArray<FGASPInteractionRep> InteractionReps{};

	// This participant's result, filled locally from InteractionReps.
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Interaction")
	FPoseSearchBlueprintResult InteractionResult{};

private:
	void FinishInteraction();

	TWeakObjectPtr<AGASPCharacter> CharacterOwner{};

	UPROPERTY(Transient)
	TArray<TObjectPtr<AGASPCharacter>> Participants{};

	bool RunInteractionSearch(const UPoseSearchDatabase* Database, const TArray<FName>& InitiatorRoles,
	                          const TArray<FName>& TargetRoles, const TArray<AActor*>& Candidates,
	                          TArray<FGASPInteractionRep>& OutReps) const;

	// Indexed by role.
	static TArray<TObjectPtr<const UObject>> MakeAnimContexts(TArrayView<const FGASPInteractionRep> Reps);
};
