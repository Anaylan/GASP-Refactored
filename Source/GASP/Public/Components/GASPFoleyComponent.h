// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "Components/ActorComponent.h"
#include "Interfaces/GASPFoleyInterface.h"
#include "GASPFoleyComponent.generated.h"

class UAudioComponent;
class UGASPFoleyLibrary;
class UNiagaraComponent;

/** Plays the foley events of its owner with its own libraries. */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class GASP_API UGASPFoleyComponent : public UActorComponent, public IGASPFoleyInterface
{
	GENERATED_BODY()

public:
	UGASPFoleyComponent();

	virtual TArray<FGASPFoleyOut> PlayFoley_Implementation(const FGameplayTag Event, USceneComponent* AttachComponent,
	                                                       const FName SocketName, const EPhysicalSurface Surface,
	                                                       const FGASPFoleyParams& Params) override;

	/**
	 * Replaces the libraries, for example with those of other shoes. An empty list brings back the ones set in the
	 * component. Not replicated: call it on every client.
	 */
	UFUNCTION(BlueprintCallable, Category = "Foley")
	void SetLibraries(const TArray<UGASPFoleyLibrary*>& NewLibraries);

protected:
	virtual void OnRegister() override;
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** The libraries that play now. */
	const TArray<TObjectPtr<UGASPFoleyLibrary>>& GetLibraries() const;

	/** Starts loading the effects of the libraries, so that the first events are heard. */
	void LoadLibraries() const;

	/** Each library adds its own effects. */
	UPROPERTY(EditAnywhere, Category = "Foley")
	TArray<TObjectPtr<UGASPFoleyLibrary>> Libraries;

	/** Play instead of Libraries, unless empty. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Foley")
	TArray<TObjectPtr<UGASPFoleyLibrary>> CurrentLibraries;

	/** Sounds of this component. Weak, so that the list does not keep the finished ones in memory. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Foley")
	TArray<TWeakObjectPtr<UAudioComponent>> ActiveAudioComponents;

	/** Particles of this component. They belong to the world, so nothing else stops them with the owner. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Foley")
	TArray<TWeakObjectPtr<UNiagaraComponent>> ActiveNiagaraComponents;
};
