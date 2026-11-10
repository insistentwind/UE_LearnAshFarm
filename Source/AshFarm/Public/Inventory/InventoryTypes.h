#pragma once

#include "CoreMinimal.h"
#include "InventoryTypes.generated.h"
// 资源配置
UENUM(BlueprintType)
enum class EResourcesType : uint8
{
    None UMETA(DisplayName = "无"),
    Water UMETA(DisplayName = "水"),
    Wood UMETA(DisplayName = "木材"),
    Soil UMETA(DisplayName = "泥土"),
    Fertilizer UMETA(DisplayName = "肥料"),
    Waste UMETA(DisplayName = "废料"),
    Gold UMETA(DisplayName = "金币"),
    Tool UMETA(DisplayName = "工具"),
    Plant UMETA(DisplayName = "种子"),
};

UENUM(BlueprintType)
enum class EInventorySortType : uint8
{
    TypeAscending UMETA(DisplayName = "类型升序"),
    TypeDescending UMETA(DisplayName = "类型降序"),
    CountAscending UMETA(DisplayName = "数量升序"),
    CountDescending UMETA(DisplayName = "数量降序")
};

USTRUCT(BlueprintType)
struct FResourcesConfig
{
    GENERATED_BODY()
    // 资源类型
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源类型", DisplayName = "资源类型")
    EResourcesType Type = EResourcesType::Water;

    // 显示名称
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "显示名称")
    FText DisplayName = FText::FromString(TEXT("水"));

    // 详情
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "详情")
    FText Description = FText::FromString(TEXT("这是水，我好困"));

    // 最大数量
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "最大数量")
    int32 MaxCapacity = 2000;

    // 图标
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "图标")
    TSoftObjectPtr<UTexture2D> Icon;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "低库存阈值百分比")
    float LowThresholdPercent = 0.2f; // 低库存阈值百分比，低于这个百分比会触发低库存事件
};

// 用于一次性传入多个资源类型和数量的结构体
USTRUCT(BlueprintType)
struct FResourceBundle
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源包")
    EResourcesType Type;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源包")
    int32 Count;
};