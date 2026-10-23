// Fill out your copyright notice in the Description page of Project Settings.

#include "Plants/AshPotato.h"
#include "AshFarm.h"

UAshPotato::UAshPotato()
{
}

void UAshPotato::OnMatured()
{
    Super::OnMatured();
    UE_LOG(A_LogAshFarm, Warning, TEXT("土豆鼓包"));
}
// 返回生长速度
float UAshPotato::EvaluateFertility(float Fertility)
{
    if (Fertility >= AshPotatoDefaults::FERTILITY_NORMAL_THRESHOLD)
    {
        return 1.0f; // growth_speed
    }
    else if (Fertility >= AshPotatoDefaults::FERTILITY_STOP_THRESHOLD && Fertility < AshPotatoDefaults::FERTILITY_NORMAL_THRESHOLD)
    {
        return 0.8f; // growth_speed
    }
    return 0.0f; // growth_speed
}

float UAshPotato::EvaluateMoisture(float Moisture)
{
    if (Moisture >= AshPotatoDefaults::MOISTURE_THRESHOLD)
    {
        return 0.5f; // growth_speed
    }
    return 1.f; // growth_speed
}
