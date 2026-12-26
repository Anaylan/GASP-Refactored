// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "GASPDataAssetFactory.h"
#include "GASPLinkedAnimInstanceSetFactory.generated.h"

/** Creates a linked anim instance set from the Content Browser. */
UCLASS()
class UGASPLinkedAnimInstanceSetFactory : public UGASPDataAssetFactory
{
	GENERATED_BODY()

public:
	UGASPLinkedAnimInstanceSetFactory();
};
