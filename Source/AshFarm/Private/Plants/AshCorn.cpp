// Fill out your copyright notice in the Description page of Project Settings.

#include "Plants/AshCorn.h"
#include "AshFarm.h"

UAshCorn::UAshCorn()
{
}
void UAshCorn::Grow(float DeltaTime,
                    const FPlantGrowthContext &GrowthContext)
{
    // 实现生长逻辑
    // if (Moisture > 0.5f)
    // {
    //     GrowSpeedMulti = 2.f;
    // }
    // else if (Moisture < 0.2f)
    // {
    //     GrowSpeedMulti = 0.5f;
    // }

    // GrowSpeedMulti = EvaluateFertility(Fertility) *
    //                  EvaluateTemperature(Temperature) *
    //                  EvaluateRadiationLevel(RadiationLevel) *
    //                  EvaluateToxicity(Texicity) *
    //                  EvaluateSoilQuality(SoilQuality) *
    //                  EvaluateMoisture(Moisture);

    Super::Grow(DeltaTime, GrowthContext);
}

void UAshCorn::OnMatured()
{
    Super::OnMatured();
    UE_LOG(A_LogAshFarm, Warning, TEXT("灰烬玉米可以开始收割了"));
}

float UAshCorn::EvaluateFertility(float Fertility)
{
    if (Fertility < PlantBedDefaults::FERTILITY_POOR_THRESHOLD)
    {
        return 0.8f; // 肥力过低，生长速度减半
    }
    else if (Fertility > PlantBedDefaults::FERTILITY_FERTILE_THRESHOLD)
    {
        return 1.5f; // 肥力过高，生长速度加快
    }
    return 1.0f; // 正常肥力，生长速度不变
}

float UAshCorn::EvaluateTemperature(float Temperature)
{
    if (Temperature < 10.0f || Temperature > 35.0f)
    {
        return 0.0f; // 温度过低或过高，生长速度减半
    }
    return 1.0f; // 正常温度，生长速度不变
}

float UAshCorn::EvaluateRadiationLevel(float RadiationLevel)
{
    if (RadiationLevel > 0.f)
    {
        return 0.0f; // 辐射等级过高，不声张
    }
    return 1.0f; // 正常辐射等级，生长速度不变
}

float UAshCorn::EvaluateMoisture(float Moisture)
{
    if (Moisture < 0.1f)
    {
        return 0.5f; // 湿度过低，生长速度减半
    }
    else if (Moisture > 0.9f)
    {
        return 0.5f; // 湿度过高，生长速度加快
    }
    return 1.0f; // 正常湿度，生长速度不变
}

float UAshCorn::EvaluateToxicity(float Toxicity)
{
    if (Toxicity > 0.f)
    {
        return 0.0f; // 毒性等级过高，不生长
    }
    return 1.0f; // 正常毒性等级，生长速度不变
}

float UAshCorn::EvaluateSoilQuality(ESoilQuality SoilQuality)
{
    switch (SoilQuality)
    {
    case ESoilQuality::Fertile:
        return 1.5f; // 肥沃土壤，生长速度加快
    case ESoilQuality::Normal:
        return 1.0f; // 正常土壤，生长速度不变
    case ESoilQuality::Poor:
        return 0.8f; // 贫瘠土壤，生长速度减半
    case ESoilQuality::Saline:
        return 0.0f; // 盐碱地，不生长
    default:
        return 1.0f; // 默认情况下，生长速度不变
    }
}
