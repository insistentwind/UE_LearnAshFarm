// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Plants/PlantBase.h"
#include "AshPotato.generated.h"

/**
 *
 */

namespace AshPotatoDefaults
{
	static constexpr float FERTILITY_NORMAL_THRESHOLD = 50.f;
	static constexpr float FERTILITY_STOP_THRESHOLD = 20.f;
	static constexpr float MOISTURE_THRESHOLD = 0.8f;

}
UCLASS()
class ASHFARM_API UAshPotato : public UPlantBase
{
	GENERATED_BODY()

	UAshPotato();

	virtual void OnMatured() override;

	virtual FString GetDescription() const override
	{
		return TEXT("灰烬土豆是一种适应性强的作物，能够在较低肥力和湿度条件下生长。");
	}

	virtual float EvaluateFertility(float Fertility) override;

	virtual float EvaluateMoisture(float Moisture) override;
};
