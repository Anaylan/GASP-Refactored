// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "UObject/ObjectPtr.h"
#include "GASPFoleyTypes.generated.h"

class UAudioComponent;
class UDecalComponent;
class UNiagaraComponent;

USTRUCT(BlueprintType)
struct FGASPFoleyOut
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UAudioComponent> AudioComponent{};

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UDecalComponent> DecalComponent{};

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UNiagaraComponent> NiagaraComponent{};
};

USTRUCT(BlueprintType)
struct FGASPFoleyParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GASP")
	bool bSpawnSound{true};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GASP")
	bool bSpawnDecal{true};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GASP")
	bool bSpawnParticleSystem{true};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GASP", Meta = (ClampMin = 0, ForceUnits = "x"))
	float VolumeMultiplier{1.f};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GASP", Meta = (ClampMin = 0, ForceUnits = "x"))
	float PitchMultiplier{1.f};
};
