// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Plants/PlantBase.h"
#include "RadiationCactus.generated.h"

/**
 * A plant that can withstand high levels of radiation.
 */
UCLASS(BlueprintType, Blueprintable, meta = (DisplayName = "辐射仙人掌"))
class ASHFARM_API URadiationCactus : public UPlantBase
{
	GENERATED_BODY()

public:
	URadiationCactus();

	virtual float EvaluateSoilType(ESoilType SoilType) override;

	virtual float EvaluateRadiationLevel(float RadiationLevel) override;
};
