// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Plants/PlantBase.h"
#include "AshCorn.generated.h"

/**
 *
 */
UCLASS(BlueprintType, Blueprintable, meta = (DisplayName = "灰烬玉米"))

class ASHFARM_API UAshCorn : public UPlantBase
{
	GENERATED_BODY()

public:
	UAshCorn();
	// 重写父类
	virtual void Grow(float DeltaTime,
					  const FPlantGrowthContext &GrowthContext) override;

	virtual void OnMatured() override;

	virtual FString GetDescription() const override
	{
		return FString::Printf(TEXT("最基础的作物，哪里都可以种植"));
	}

	// virtual float EvaluateSoilType(ESoilType SoilType) override;

	virtual float EvaluateFertility(float Fertility) override;
	virtual float EvaluateTemperature(float Temperature) override;

	virtual float EvaluateRadiationLevel(float RadiationLevel) override;

	virtual float EvaluateToxicity(float Toxicity) override;
	virtual float EvaluateSoilQuality(ESoilQuality SoilQuality) override;

	virtual float EvaluateMoisture(float Moisture) override;
};
