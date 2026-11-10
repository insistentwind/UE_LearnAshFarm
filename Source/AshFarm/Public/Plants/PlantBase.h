// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Actors/PlantBedTypes.h"
#include "PlantTypes.h"
#include "PlantBase.generated.h"

// ===== PlantBase.h 顶部 =====

// 声明一个"作物成熟"委托：参数是成熟的植物指针
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlantMatured, UPlantBase*, Plant);

namespace PlantDefaults
{
static const float GROWTH_PROGRESS_THRESHOLD = 30.f; // 成长阈值

static const float FLOWERING_PROGRESS_THRESHOLD = 60.f; // 开花阈值

static const float QUALITY_EXCELLENT_THRESHOLD = 5.0f; // 优质阈值
static const float QUALITY_NORMAL_THRESHOLD = 15.0f;   // 普通阈值
static const float QUALITY_DRY_THRESHOLD = 30.0f;      // 干扁阈值

} // namespace PlantDefaults

UENUM(BlueprintType)
enum class EGrowthStage : uint8
{
    Seedling UMETA(DisplayName = "幼苗期"),
    Growth UMETA(DisplayName = "生长期"),
    Flowering UMETA(DisplayName = "开花期"),
    Mature UMETA(DisplayName = "成熟期"),
    Dead UMETA(DisplayName = "死亡期")
};

UENUM(BlueprintType)
enum class EQuality : uint8
{
    Excellent UMETA(DisplayName = "优质"),
    Normal UMETA(DisplayName = "普通"),
    Dry UMETA(DisplayName = "干瘪")
};
/**
 * 植物基类
 * Abstract表示该类不能被实例化，只能被继承,抽象类
 * BlueprintType,可以作为蓝图变量使用, 蓝图类型
 * BlueprintPrintable,可以在蓝图中创建该类的子类, 蓝图可打印
 *
 */
UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced, ClassGroup = "AshFarm|种植系统",
       meta = (DisplayName = "植物基类"))
class ASHFARM_API UPlantBase : public UObject
{
    GENERATED_BODY()

public:
    UPlantBase() = default;

    ~UPlantBase() = default;
    // 党构造结束后调用, 用于初始化属性
    virtual void PostInitProperties() override;
#if WITH_EDITOR
    // 当属性改变时调用, 用于更新属性到蓝图中显示
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

#pragma region 植物属性

    // ================
    // 植物成熟事件
    // ================
    // blueprintAssignable表示该事件可以在蓝图中绑定, 绑定的函数必须是UFUNCTION(BlueprintCallable)
    UPROPERTY(BlueprintAssignable, Category = "植物|成熟事件", meta = (DisplayName = "植物成熟事件"))
    FOnPlantMatured OnPlantMatured; // 植物成熟事件

    // abandon，use as sturct FPlantConfig instead
    // 	// ============== 植物属性 ==============
    // 	// 植物配置属性 config
    // 	// ============= 植物属性 ==============
    // 	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物", meta =
    // (DisplayName = "植物名称")) 	FString PlantName;

    // 	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据",
    // meta = (DisplayName = "生长速度")) 	float GrowthSpeed = 1.0f; //
    // 生长速度

    // 	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category =
    // "植物|生长数据", meta = (DisplayName = "每秒水分消耗量")) 	float
    // WaterConsumption = 0.01f; // 水分消耗量

    // 	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category =
    // "植物|生长数据", meta = (DisplayName = "每秒肥力消耗量")) 	float
    // FertilityConsumption = 0.01f; // 肥料消耗量

    // 	// 已废弃, 已经使用envRate来计算生长速度
    // 	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category =
    // "植物|生长数据", meta = (DisplayName = "生长速度倍率"))
    // 	// float GrowSpeedMulti = 1.0f; // 生长速度倍率
    // 	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category =
    // "植物|生长数据", meta = (DisplayName = "成熟进度")) 	float
    // MatureProgress = 100.0f; // 成熟所需要的生长进度

    // 	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category =
    // "植物|生长数据", meta = (DisplayName = "逆境值")) 	float Stress = 0.0f; //
    // 逆境值

    // 	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|生长数据",
    // meta = (DisplayName = "敏感度")) 	float Sens = 1.f; // 敏感度

    // 	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category =
    // "植物|生长数据", meta = (DisplayName = "环境适应率")) 	float EnvRate =
    // 0.f;
    // // 环境适应率

    // #pragma region 植物外观
    // 	// 网格体
    // 	// 幼苗期
    // 	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|外观", meta
    // = (DisplayName = "幼苗期网格体")) 	TObjectPtr<UStaticMesh> Mesh;
    // 	// 生长期
    // 	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|外观", meta
    // = (DisplayName = "生长期网格体")) 	TObjectPtr<UStaticMesh> GrowthMesh;
    // 	// 开花期
    // 	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|外观", meta
    // = (DisplayName = "开花期网格体")) 	TObjectPtr<UStaticMesh> FloweringMesh;
    // 	// 成熟期
    // 	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物|外观", meta
    // = (DisplayName = "成熟网格体")) 	TObjectPtr<UStaticMesh> MatureMesh;

    // #pragma endregion 植物外观

    // ============= 植物运行时状态 ==============
    // 植物运行时状态 runtime state
    // ============= 植物运行时状态 ==============

    // 植物数据配置表

    static TObjectPtr<UDataTable> PlantDataTable;
    static void LoadPlantDataTable();

    // 从植物数据配置表加载植物配置属性 by rowname
    bool LoadFromPlantDataTable();

    void InitializePlantByDataTableRow();
    // 拿取数据 行名称
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物",
              meta = (DisplayName = "RowName", GetOptions = "GetPlantNames"))
    FName RowName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "植物", meta = (DisplayName = "植物配置属性"))
    FPlantConfig PlantConfig; // 植物配置属性

    UFUNCTION(CallInEditor, Category = "植物", meta = (DisplayName = "获取植物名称列表"))
    TArray<FName> GetPlantNames() const;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "植物|生长数据", meta = (DisplayName = "植物质量"))
    EQuality PlantQuality = EQuality::Excellent; // 植物质量

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "植物|生长数据", meta = (DisplayName = "生长进度"))
    float GrowProgress = 0.0f; // 生长进度

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "植物|生长数据", meta = (DisplayName = "是否成熟"))
    bool bIsMature = false; // 判断是否成熟

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "植物|生长数据", meta = (DisplayName = "生长阶段"))
    EGrowthStage GrowthStage = EGrowthStage::Seedling; // 生长阶段

#pragma endregion 植物属性

#pragma region 植物功能函数

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "设置生长阶段"))
    virtual bool SetGrowthStage();

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取生长阶段枚举"))
    virtual EGrowthStage GetGrowthStage() const
    {
        return GrowthStage;
    }

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取生长阶段文字"))
    virtual FString GetGrowthStageText() const;

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取植物质量文字"))
    virtual FString GetQualityText() const; // 获取植物质量

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "评估植物质量"))
    EQuality EvaluateQuality() const; // 评估植物质量

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "设置植物质量"))
    void SetPlantQuality();

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取生长进度"))
    float GetGrowthProgress() const
    {
        return GrowProgress;
    }

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取逆境值"))
    float GetStress() const
    {
        return PlantConfig.Stress;
    }

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取水分消耗量"))
    float GetWaterConsumption() const
    {
        return PlantConfig.WaterConsumption;
    }

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取肥力消耗量"))
    float GetFertilityConsumption() const
    {
        return PlantConfig.FertilityConsumption;
    }

    // 获取名称
    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取植物名称"))
    virtual FString GetPlantName() const
    {
        return PlantConfig.PlantName;
    }
    // 生长
    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "生长"))
    virtual void Grow(UPARAM(DisplayName = "Tick时间") float DeltaTime, const FPlantGrowthContext& GrowthContext);

    // 成熟通知
    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "成熟"))
    virtual void OnMatured();

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取描述"))
    virtual FString GetDescription() const PURE_VIRTUAL(, return FString(TEXT("一种农作物")););

    virtual float EvaluateSoilQuality(ESoilQuality SoilQuality)
    {
        return PlantConfig.PreferredSoilQuality == SoilQuality ? 1.2f : 1.f;
    }
    virtual float EvaluateSoilType(ESoilType SoilType)
    {
        return PlantConfig.PreferredSoilType == SoilType ? 1.2f : 1.f;
    };
    virtual float EvaluateFertility(float Fertility)
    {
        return PlantConfig.FertilityRange.Evaluate(Fertility);
    };

    virtual float EvaluateMoisture(float Moisture)
    {
        return PlantConfig.MoistureRange.Evaluate(Moisture);
    };

    virtual float EvaluateTemperature(float Temperature)
    {
        return PlantConfig.TemperatureRange.Evaluate(Temperature);
    };

    virtual float EvaluateRadiationLevel(float RadiationLevel)
    {
        return PlantConfig.RadiationLevelRange.Evaluate(RadiationLevel);
    };

    virtual float EvaluateToxicity(float Toxicity)
    {
        return PlantConfig.ToxicityRange.Evaluate(Toxicity);
    };

    virtual float EvaluateWindSpeed(float WindSpeed)
    {
        return PlantConfig.WindSpeedRange.Evaluate(WindSpeed);
    };
    virtual float EvaluateLightIntensity(float LightIntensity)
    {
        return PlantConfig.LightIntensityRange.Evaluate(LightIntensity);
    };
    // 根据生长进度获取网格体
    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取网格体"))
    virtual UStaticMesh* GetMeshByGrowthProgress();

#pragma endregion 植物功能函数

#pragma region 课后挑战5

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "植物|生长数据", meta = (DisplayName = "总生长时间"))
    float TotalGrowthTime = 0.f; // 总生长时间

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "是否死亡"))
    bool IsDead();
    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取总生长时间文本"))
    FString GetGrowthTimeText() const;

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "计算收获数量"))
    float CalculateHarvest() const;

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "死亡植物死亡"))
    void OnPlantDead();
#pragma endregion 课后挑战5

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "获取生长进度百分比"))
    float GetGrowthProgressPercentage() const;
};
