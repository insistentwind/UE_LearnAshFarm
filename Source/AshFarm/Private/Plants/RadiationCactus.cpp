// Fill out your copyright notice in the Description page of Project Settings.

#include "Plants/RadiationCactus.h"

URadiationCactus::URadiationCactus()
{
    RowName = TEXT("辐射仙人掌");
}
// ...

// todo:循环引用了，这次不是枚举，而是成员变量，如何解决
float URadiationCactus::EvaluateSoilType(ESoilType SoilType)
{
    // 辐射仙人掌对土壤质量的适应性较强，返回一个较高的适应性值
    if (ESoilType::Sand == SoilType)
    {
        return 1.5f; // 沙土对辐射仙人掌的适应性更高
    }
    return 1.0f; // 可以根据实际需求调整这个值
}

float URadiationCactus::EvaluateRadiationLevel(float RadiationLevel)
{
    if (RadiationLevel == 1.f)
    {
        return 1.f; // 辐射水平较高时，辐射仙人掌的生长速度加快
    }
    return 0.f;
}
