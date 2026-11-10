// Fill out your copyright notice in the Description page of Project Settings.

#include "Plants/PlantBase.h"
#include "AshFarm.h"

TObjectPtr<UDataTable> UPlantBase::PlantDataTable = nullptr;

void UPlantBase::PostInitProperties()
{
    Super::PostInitProperties();

    LoadPlantDataTable();
    LoadFromPlantDataTable();
}

void UPlantBase::InitializePlantByDataTableRow()
{
    LoadPlantDataTable();
    LoadFromPlantDataTable();
}

#if WITH_EDITOR
void UPlantBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);

    if (RowName != NAME_None)
    {
        // 加载配置表
        LoadPlantDataTable();
        // 加栽植物属性
        LoadFromPlantDataTable();
    }
    else
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("rowname为空，蓝图中实时加载失败"));
    }
}

#endif

void UPlantBase::LoadPlantDataTable()
{
    PlantDataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/0_/Plant/DT_Plants.DT_Plants"));
    if (!PlantDataTable)
    {
        UE_LOG(A_LogAshFarm, Error, TEXT("无法加载植物数据配置表"));
        return;
    }
    else
    {
        UE_LOG(A_LogAshFarm, Log, TEXT("成功加载植物数据配置表"));
    }
}

void UPlantBase::Grow(float DeltaTime, const FPlantGrowthContext& GrowthContext)

{

    PlantConfig.EnvRate = EvaluateFertility(GrowthContext.Fertility) * EvaluateTemperature(GrowthContext.Temperature) *
                          EvaluateRadiationLevel(GrowthContext.RadiationLevel) *
                          EvaluateToxicity(GrowthContext.Toxicity) * EvaluateSoilQuality(GrowthContext.SoilQuality) *
                          EvaluateMoisture(GrowthContext.Moisture) * EvaluateSoilType(GrowthContext.SoilType);

    // 更新总生长时间
    TotalGrowthTime += DeltaTime;

    if (TotalGrowthTime >= PlantConfig.MaxGrowthDays && !bIsMature)
    {
        GrowthStage = EGrowthStage::Dead;
        OnPlantDead();
        return;
    }
    // 实现生长逻辑
    if (GrowthContext.Moisture <= 0.0f || bIsMature)
    {
        return;
    }

    if (PlantConfig.EnvRate < 1.f)
    {
        PlantConfig.Stress +=
            (1.f - PlantConfig.EnvRate) * DeltaTime * PlantConfig.Sens; // 逆境值增加，敏感度越高，逆境值增加越快
        PlantConfig.Stress = FMath::Clamp(PlantConfig.Stress, 0.0f, 1.f);
        SetPlantQuality();
    }

    GrowProgress += PlantConfig.GrowthSpeed * PlantConfig.EnvRate * DeltaTime * 10;
    GrowProgress = FMath::Clamp(GrowProgress, 0.0f, PlantConfig.MatureProgress);

    if (GrowProgress >= PlantConfig.MatureProgress)
    {
        bIsMature = true;
        OnMatured();
    }
}

float UPlantBase::GetGrowthProgressPercentage() const
{
    return GrowProgress / PlantConfig.MatureProgress;
}
void UPlantBase::OnMatured()
{
    // 成熟后的逻辑处理
    // 可以在这里触发事件或通知其他系统
    OnPlantMatured.Broadcast(this); // 广播植物成熟事件
    UE_LOG(A_LogAshFarm, Warning, TEXT("【广播】:植物 %s 成熟了"), *GetPlantName());
}

UStaticMesh* UPlantBase::GetMeshByGrowthProgress()
{
    // if (GrowProgress < PlantDefaults::GROWTH_PROGRESS_THRESHOLD)
    // {
    //     return Mesh; // 幼苗期
    // }
    // else if (GrowProgress < PlantDefaults::FLOWERING_PROGRESS_THRESHOLD)
    // {
    //     return GrowthMesh; // 生长期
    // }
    // else if (GrowProgress < MatureProgress)
    // {
    //     return FloweringMesh; // 开花期
    // }
    // else
    // {
    //     return MatureMesh; // 成熟期
    // }

    switch (GrowthStage)
    {
    case EGrowthStage::Seedling:
        return PlantConfig.Mesh.LoadSynchronous(); // 幼苗期
    case EGrowthStage::Growth:
        return PlantConfig.GrowthMesh.LoadSynchronous(); // 生長期
    case EGrowthStage::Flowering:
        return PlantConfig.FloweringMesh.LoadSynchronous(); // 开花期
    case EGrowthStage::Mature:
        return PlantConfig.MatureMesh.LoadSynchronous(); // 成熟期
    default:
        return nullptr;
    }
}

TArray<FName> UPlantBase::GetPlantNames() const
{
    TArray<FName> Names;
    if (UPlantBase::PlantDataTable)
    {
        Names = UPlantBase::PlantDataTable->GetRowNames();
    }
    return Names;
}

bool UPlantBase::SetGrowthStage()
{
    EGrowthStage tmp;

    if (GrowProgress < PlantDefaults::GROWTH_PROGRESS_THRESHOLD)
    {
        tmp = EGrowthStage::Seedling;
    }
    else if (GrowProgress < PlantDefaults::FLOWERING_PROGRESS_THRESHOLD)
    {
        tmp = EGrowthStage::Growth;
    }
    else if (GrowProgress < PlantConfig.MatureProgress)
    {
        tmp = EGrowthStage::Flowering;
    }
    else
    {
        tmp = EGrowthStage::Mature;
    }
    if (tmp != GrowthStage)
    {
        GrowthStage = tmp;
        return true;
    }
    return false;
}

FString UPlantBase::GetGrowthStageText() const
{
    return StaticEnum<EGrowthStage>()->GetDisplayNameTextByValue(static_cast<int64>(GrowthStage)).ToString();
}

FString UPlantBase::GetQualityText() const
{
    return StaticEnum<EQuality>()->GetDisplayNameTextByValue(static_cast<int64>(EvaluateQuality())).ToString();
}

EQuality UPlantBase::EvaluateQuality() const
{
    if (PlantConfig.Stress <= PlantDefaults::QUALITY_EXCELLENT_THRESHOLD)
    {
        return EQuality::Excellent;
    }
    else if (PlantConfig.Stress <= PlantDefaults::QUALITY_NORMAL_THRESHOLD)
    {
        return EQuality::Normal;
    }
    else
    {
        return EQuality::Dry;
    }
}

void UPlantBase::SetPlantQuality()
{
    if (PlantConfig.Stress <= PlantDefaults::QUALITY_EXCELLENT_THRESHOLD)
    {
        PlantQuality = EQuality::Excellent;
    }
    else if (PlantConfig.Stress <= PlantDefaults::QUALITY_NORMAL_THRESHOLD)
    {
        PlantQuality = EQuality::Normal;
    }
    else
    {
        PlantQuality = EQuality::Dry;
    }
}

bool UPlantBase::LoadFromPlantDataTable()
{
    if (!PlantDataTable)
    {
        UE_LOG(A_LogAshFarm, Error, TEXT("植物数据配置表未加载"));
        return false;
    }

    FPlantConfig* FoundRow = UPlantBase::PlantDataTable->FindRow<FPlantConfig>(RowName, TEXT("LoadFromPlantDataTable"));

    if (!FoundRow)
    {
        UE_LOG(A_LogAshFarm, Error, TEXT("未找到植物配置属性: %s"), *RowName.ToString());
        return false;
    }
    PlantConfig = *FoundRow;
    UE_LOG(A_LogAshFarm, Log, TEXT("成功加载植物配置属性,植物名称: %s"), *PlantConfig.PlantName);
    return true;
}

// 计算植物收货量
float UPlantBase::CalculateHarvest() const
{
    // 计算收获数量的逻辑
    // 这里可以根据植物的成熟度、质量等属性来计算收获数量
    float HarvestAmount = 0.0f;

    if (bIsMature)
    {
        // 假设收获数量与植物质量和成熟度相关
        float QualityFactor = 1.0f;
        switch (PlantQuality)
        {
        case EQuality::Excellent:
            QualityFactor = 1.2f;
            break;
        case EQuality::Normal:
            QualityFactor = 1.0f;
            break;
        case EQuality::Dry:
            QualityFactor = 0.5f;
            break;
        default:
            break;
        }

        HarvestAmount = PlantConfig.BaseHarvestAmount * QualityFactor;
    }

    return HarvestAmount;
}

FString UPlantBase::GetGrowthTimeText() const
{
    int32 TotalSeconds = static_cast<int32>(TotalGrowthTime);
    int32 Hours = TotalSeconds / 3600;
    int32 Minutes = (TotalSeconds % 3600) / 60;
    int32 Seconds = TotalSeconds % 60;

    return FString::Printf(TEXT("%02d时:%02d分:%02d秒"), Hours, Minutes, Seconds);
}

bool UPlantBase::IsDead()
{
    // todo 这里为了方便测试，已经生长时间没有除以60*60,等后面改回来
    if (TotalGrowthTime >= PlantConfig.MaxGrowthDays && !bIsMature)
    {
        GrowthStage = EGrowthStage::Dead;
        return true;
    }
    return false;
}

void UPlantBase::OnPlantDead()
{
    GrowthStage = EGrowthStage::Dead;
    UE_LOG(A_LogAshFarm, Warning, TEXT("植物 %s 已死亡"), *GetPlantName());
}