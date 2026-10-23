#pragma once

#include "CoreMinimal.h"
#include "PlantBedTypes.generated.h"

#define GROWTH_SPEED_SALINE 0.0f        // 盐碱地生长速度为0
#define FERTILITY_SALINE_THRESHOLD 10.f // 盐碱地阈值

namespace PlantBedDefaults
{
    static constexpr float GROWTH_SPEED_NORMAL = 1.0f;
    static constexpr float GROWTH_SPEED_FERTILE = 1.5f;
    static constexpr float GROWTH_SPEED_POOR = 0.5f;

    static constexpr float SOIL_MAX_FERTILITY = 100.f;          // 最大土壤肥力
    static constexpr float DEFAULT_SOIL_FERTILITY = 60.f;       // 默认土壤肥力
    static constexpr float DEFAULT_SOIL_FERTILITY_LEVEL = 60.f; // 默认土壤肥力等级
    static constexpr float FERTILITY_FERTILE_THRESHOLD = 80.f;  // 肥沃阈值
    static constexpr float FERTILITY_POOR_THRESHOLD = 30.f;     // 正常阈值
    static constexpr float DEFAULT_SOIL_MOISTURE = 0.5f;        // 默认土壤湿度

    static constexpr float FERTILITY_LOSS_PER_RADIATION = 0.1f; // 土壤辐射损失肥力

    static constexpr float FERTILITY_LOSS_PER_AUTO = 0.01f; // 默认土壤自然损失肥力
    static constexpr float MAX_SOIL_MOISTURE = 1.f;         // 最大土壤湿度

    static constexpr float DEFAULT_SOIL_MOISTURE_PER_SECOND = 0.005f; // 默认土壤湿度变化速度
    static constexpr float POOR_MOISTURE_LOSS_MULTI = 2.0f;           // 贫瘠土壤湿度损失速度
    static constexpr float NORMAL_MOISTURE_LOSS_MULTI = 1.0f;         // 正常土壤湿度损失速度
    static constexpr float FERTILITY_MOISTURE_LOSS_MULTI = 0.5f;      // 肥沃土壤湿度损失速度
    static constexpr float SALINE_MOISTURE_LOSS_MULTI = 4.0f;         // 盐碱地土壤湿度损失速度

    static constexpr float FERTILITY_RECOVERY_PER_SECOND = 0.2f; // 土壤自愈速度

    static constexpr float SOIL_MOISTURE_LOSS_RATE_SAND = 2.f;  // 沙土土壤损失速度
    static constexpr float SOIL_MOISTURE_LOSS_RATE_LOAM = 1.f;  // 泥土土壤损失速度
    static constexpr float SOIL_MOISTURE_LOSS_RATE_CLAY = 0.5f; // 黏土土壤损失速度

    static constexpr float SOIL_FERTILITY_LOSS_RATE_SAND = 1.5f; // 沙土土壤肥力损失速度
    static constexpr float SOIL_FERTILITY_LOSS_RATE_LOAM = 1.f;  // 泥土土壤肥力损失速度
    static constexpr float SOIL_FERTILITY_LOSS_RATE_CLAY = 0.7f; // 黏土土壤肥力损失速度
}

// 定义反射
UENUM(BlueprintType)
enum class ESoilQuality : uint8
{
    Fertile UMETA(DisplayName = "肥沃"),
    Normal UMETA(DisplayName = "正常"),
    Poor UMETA(DisplayName = "贫瘠"),
    Saline UMETA(DisplayName = "盐碱地")
};

UENUM(BlueprintType)
enum class ESoilType : uint8
{
    Sand UMETA(DisplayName = "沙土"),
    Loam UMETA(DisplayName = "泥土"),
    Clay UMETA(DisplayName = "黏土")
};