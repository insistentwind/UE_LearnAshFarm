#pragma once

#include "CoreMinimal.h"
#include "Actors/PlantBedTypes.h"
#include "PlantTypes.generated.h"
// 植物生长环境
USTRUCT(BlueprintType)
struct FPlantGrowthContext
{
    GENERATED_BODY()

    FPlantGrowthContext() : Fertility(0.f),
                            Moisture(0.f),
                            Temperature(0.f),
                            RadiationLevel(0.f),
                            Toxicity(0.f),
                            SoilQuality(ESoilQuality::Normal),
                            SoilType(ESoilType::Loam)
    {
    }
#pragma region 土壤因素

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "肥力"))
    float Fertility;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "土壤湿度"))
    float Moisture;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "环境温度"))
    float Temperature;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "辐射等级"))
    float RadiationLevel;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "毒性等级"))
    float Toxicity;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "土壤质量"))
    ESoilQuality SoilQuality;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "土壤类型"))
    ESoilType SoilType;

#pragma endregion

// ============== 环境因素 ==============
#pragma region 环境因素
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "风速", clampMin = "0.0", clampMax = "100.0"))
    float WindSpeed = 0.f; // 值域怎么设置？

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "光照强度", clampMin = "0.0", clampMax = "1.0"))
    float LightIntensity = 0.5f;
#pragma endregion
};

USTRUCT(BlueprintType)
struct FPlantRange
{
    GENERATED_BODY()

    FPlantRange() = default;

    FPlantRange(float min, float optimalMIn, float optimalMax, float max)
        : Min(min),
          OptimalMIn(optimalMIn),
          OptimalMax(optimalMax),
          Max(max)
    {
    }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "最小值"))
    float Min = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "最优最小值"))
    float OptimalMIn = 0.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "最优最大值"))
    float OptimalMax = 0.6f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "最大值"))
    float Max = 1.f;

    float Evaluate(float value) const
    {
        if (value < Min || value > Max)
        {
            return 0.f; // 超出范围，生长速度为0
        }
        else if (value >= OptimalMIn && value <= OptimalMax)
        {
            return 1.f; // 在最优范围内，生长速度为1
        }
        else if (value < OptimalMIn)
        {
            float Range = OptimalMIn - Min;
            if (Range <= 0.f)
            {
                return 1.f; // 避免除以零的情况
            }
            float Alpha = (value - Min) / Range;
            return FMath::Lerp(0.f, 1.f, Alpha); // 在范围下方，线性插值计算生长速度
            // return (value - Min) / (OptimalMIn - Min); // 在最优范围下方，线性插值计算生长速度
        }
        else // value > OptimalMax
        {
            float Range = Max - OptimalMax;
            if (Range <= 0.f)
            {
                return 1.f; // 避免除以零的情况
            }
            float Alpha = (value - OptimalMax) / Range;
            return FMath::Lerp(1.f, 0.f, Alpha); // 在范围上方，线性插值计算生长速度
        }
        // return 1.f; // 默认返回1
    }
};

USTRUCT(BlueprintType, meta = (DisplayName = "植物配置属性"))
struct FPlantConfig : public FTableRowBase
{
    GENERATED_BODY()

    FPlantConfig() : PlantName(TEXT("默认植物")),
                     GrowthSpeed(1.0f),
                     WaterConsumption(0.01f),
                     FertilityConsumption(0.01f),
                     MatureProgress(100.0f),
                     Stress(0.0f),
                     Sens(1.f),
                     EnvRate(0.f)
    {
    }

    // ============== 植物属性 ==============
    // 植物配置属性 config
    // ============= 植物属性 ==============
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物", meta = (DisplayName = "植物名称"))
    FString PlantName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "生长速度"))
    float GrowthSpeed = 1.0f; // 生长速度

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "每秒水分消耗量"))
    float WaterConsumption = 0.01f; // 水分消耗量

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "每秒肥力消耗量"))
    float FertilityConsumption = 0.01f; // 肥料消耗量

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物", meta = (DisplayName = "植物描述"))
    FText Description; // 植物描述

    // 已废弃, 已经使用envRate来计算生长速度
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "生长速度倍率"))
    // float GrowSpeedMulti = 1.0f; // 生长速度倍率
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "成熟进度"))
    float MatureProgress = 100.0f; // 成熟所需要的生长进度

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "逆境值"))
    float Stress = 0.0f; // 逆境值

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "敏感度"))
    float Sens = 1.f; // 敏感度

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "环境适应率"))
    float EnvRate = 0.f; // 环境适应率

    // 环境需求

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "土壤质量"))
    ESoilQuality PreferredSoilQuality = ESoilQuality::Fertile;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "土壤类型"))
    ESoilType PreferredSoilType = ESoilType::Loam;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "肥力范围"))
    FPlantRange FertilityRange = FPlantRange(0.f, 10.f, 90.f, 100.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "水分范围"))
    FPlantRange MoistureRange = FPlantRange(0.f, 0.3f, 1.f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "温度范围"))
    FPlantRange TemperatureRange = FPlantRange(0.f, 10.f, 30.f, 40.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "辐射等级范围"))
    FPlantRange RadiationLevelRange = FPlantRange(0.f, 0.f, 0.f, 0.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "风速范围"))
    FPlantRange WindSpeedRange = FPlantRange(0.f, 0.f, 3.f, 3.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "光照强度范围"))
    FPlantRange LightIntensityRange = FPlantRange(0.f, 0.8f, 1.f, 1.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "毒度范围"))
    FPlantRange ToxicityRange = FPlantRange(0.f, 0.f, 0.f, 0.f);

#pragma region 课后挑战5
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "收获物名称"))
    FString HarvestName; // 收获物品名称

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "基础收获数量"))
    float BaseHarvestAmount = 20.0f; // 基础收获数量

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "副产品名称"))
    FString ByproductName; // 副产品名称

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "副产品产出概率"))
    float ByproductChance = 0.1f; // 副产品产出概率

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "副产品产出数量"))
    float ByproductAmount = 1.0f; // 副产品产出数量

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据", meta = (DisplayName = "最大生长天数"))
    int MaxGrowthDays = 30; // 最大生长天数
#pragma endregion 课后挑战5

#pragma region 植物外观
                            // 网格体
    // 幼苗期
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|外观", meta = (DisplayName = "幼苗期网格体"))
    TSoftObjectPtr<UStaticMesh> Mesh;
    // 生長期
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|外观", meta = (DisplayName = "生長期网格体"))
    TSoftObjectPtr<UStaticMesh> GrowthMesh;
    // 开花期
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|外观", meta = (DisplayName = "开花期网格体"))
    TSoftObjectPtr<UStaticMesh> FloweringMesh;
    // 成熟期
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|外观", meta = (DisplayName = "成熟期网格体"))
    TSoftObjectPtr<UStaticMesh> MatureMesh;

#pragma endregion 植物外观
};