// Fill out your copyright notice in the Description page of Project Settings.

#pragma once // 头文件只包含一次

#include "AshFarm.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inventory/Inventory.h"
#include "Interfaces/Interactable.h"
#include "Building/Building.h"
#include "Comps/ProgressBarComponent.h"
#include "Comps/CoolingComponent.h"
#include "Comps/FloatingTextComponent.h"
#include "Comps/HighLightComponent.h"
#include "Comps/DurabilityComponent.h"
#include "HandPump.generated.h"

namespace Hand_Pump
{
// 仅用于decimal，c++原生数据类型, 不能使用UEPROPERTY宏修饰
static constexpr float MIN_WATER_FOR_REPAIR = 5.f; // 修理水泵所需的最小水位
static constexpr float DEFAULT_MAX_WATER = 100.f;
static constexpr float DEFAULT_WATER = 40.f;
static constexpr float DEFAULT_ADD_WATER_PER_TIME = 5.f;
static constexpr float DEFAULT_DURABILITY_PER_PUMP = 5.f;
static constexpr float DEFAULT_MAX_DURABILITY = 100.f;
static constexpr float DEFAULT_DURABILITY_CRITICAL_THRESHOLD = 10.f;
static constexpr float REPAIR_RESTORE_PERCENT = 0.8f;
static constexpr int32 MAX_REPAIR_TIMES = 2;   // 最大修理次数
static constexpr int32 MAX_DRY_PUMP_COUNT = 3; // 最大干泵次数
} // namespace Hand_Pump

UCLASS()
class ASHFARM_API AHandPump : public ABuilding
{
    GENERATED_BODY()

public:
    // Sets default values for this actor's properties
    AHandPump();

#pragma region chapter7
    // 所属仓库
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "仓库", meta = (DisplayName = "所属仓库"))
    TObjectPtr<AInventory> Inventory;
#pragma endregion

#pragma region 耐久度
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
    //           meta = (DisplayName = "耐久度"))
    // float Durability = 100.0f; // 耐久度
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
    //           meta = (DisplayName = "最大耐久度", ClampMin = "50",
    //                   ClampMax = "200"))
    // float MaxDurability = Hand_Pump::DEFAULT_MAX_DURABILITY; // 最大耐久度

    // 泵水损耗
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
              meta = (DisplayName = "每次泵水损耗的耐久度", ClampMin = "0.5", ClampMax = "10"))
    float DurabilityPerPump = Hand_Pump::DEFAULT_DURABILITY_PER_PUMP; // 每次泵水损耗的耐久度

    // 耐久度危险提醒阈值
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
    //           meta = (DisplayName = "耐久度危险阈值", ClampMin = "0",
    //                   ClampMax = "50"))
    // float DurabilityCriticalThreshold = Hand_Pump::
    //     DEFAULT_DURABILITY_CRITICAL_THRESHOLD; // 耐久度危险提醒阈值threshold
#pragma endregion
    /**
     * @brief 冷却系统
     */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "冷却系统", meta = (DisplayName = "冷却组件"))
    TObjectPtr<UCoolingComponent> CoolingComponent; // 冷却组件

    //   UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "耐久度组件",
    //             meta = (DisplayName = "耐久度组件"))
    //   TObjectPtr<UDurabilityComponent> DurabilityComponent; // 耐久度组件

    // UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "浮动文本组件", meta = (DisplayName = "浮动文本组件"))
    // TObjectPtr<UFloatingTextComponent> FloatingTextComponent; // 浮动文本组件

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "冷却系统", meta = (DisplayName = "进度条组件"))
    TObjectPtr<UProgressBarComponent> CoolingProgressBarComponent; // 进度条组件
    // UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "高亮组件",
    //           meta = (DisplayName = "高亮组件"))
    // TObjectPtr<UHighLightComponent> HighLightComponent;
/**
 * @brief 当前水位
 */
#pragma region 水位参数
    // 当前水位
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
              meta = (DisplayName = "当前水位", ClampMin = "0"))
    float CurrentWater = Hand_Pump::DEFAULT_WATER;
    // 最大水位
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
              meta = (DisplayName = "最大水位", ClampMin = "50", ClampMax = "500"))
    float MaxWater = Hand_Pump::DEFAULT_MAX_WATER;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态", meta = (DisplayName = "每次加水量"))
    float AddWaterPerTime = Hand_Pump::DEFAULT_ADD_WATER_PER_TIME; // 每次加水量

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "水箱状态", meta = (DisplayName = "泵水次数"))
    int32 PumpCount = 0; // 泵水次数

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "水箱状态",
              meta = (DisplayName = "水泵剩余修复次数", ClampMin = "0", ClampMax = "5"))
    int32 RepairTimeLeft = Hand_Pump::MAX_REPAIR_TIMES; // 水泵剩余修复的次数

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态", meta = (DisplayName = "用户干泵次数"))
    int32 DryPumpCount = 0; // 干泵次数

#pragma endregion
    /**
     * @brief 判断水泵是否损坏
     */
    // 耐久度低于0
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
    //           meta = (DisplayName = "水泵是否损坏"))
    // bool bIsBroken = false; // 水泵是否损坏

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态", meta = (DisplayName = "是否正在抽水"))
    bool bIsPumping = false; // 是否正在抽水

    /**
     * @brief 设备名称
     */
    // 设备名称
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态", meta = (DisplayName = "设备名称"))
    FString DeviceName = TEXT("手压水泵"); // 可变长字符串

    // 设备ID
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态", meta = (DisplayName = "设备ID"))
    FName DeviceID = FName(
        "Pump_Default"); // 哈希标识，内部存的是整数ID，比较时快,使用cmpare函数比较，FName是不可变的，创建后不能修改

    // 设别描述
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态", meta = (DisplayName = "设备描述"))
    FText DeviceDescription = FText::FromString(TEXT("这是一个手压水泵")); // text本地化文本, 可以描述中文

#pragma region 功能函数

    // 泵水
    UFUNCTION(BlueprintCallable, Category = "手压井功能", meta = (DisplayName = "泵水"))
    float PumpWater();

    UFUNCTION(BlueprintCallable, Category = "手压井功能", meta = (DisplayName = "是否正在抽水"))
    bool IsPumping() const;

    // UFUNCTION(BlueprintCallable, Category = "手压井功能",
    //           meta = (DisplayName = "是否损坏"))
    // bool IsBroken() const;

    UFUNCTION(BlueprintCallable, Category = "手压井功能", meta = (DisplayName = "修理水泵"))
    bool FixPump(); // 修理水泵

    UFUNCTION(CallInEditor, Category = "手压井功能", meta = (DisplayName = "测试修理"))
    void TestRepair();
    UFUNCTION(BlueprintCallable, Category = "手压井功能", meta = (DisplayName = "取水"))
    float TakeWater(float WaterAmount = 10.f); // 抽水，返回实际抽取的水量

    UFUNCTION(CallInEditor, Category = "手压井功能", meta = (DisplayName = "工人维护巡视"))
    void Maintain(); // 工人维护巡视

#pragma endregion

#pragma region 统计函数

    UFUNCTION(BlueprintCallable, Category = "手压井功能", meta = (DisplayName = "获取水位百分比"))
    float GetWaterPercentage() const;

    UFUNCTION(BlueprintCallable, Category = "手压井功能", meta = (DisplayName = "获取耐久度百分比"))
    float GetDurabilityPercentage() const;

#pragma endregion

    UFUNCTION(BlueprintCallable, Category = "手压井功能", meta = (DisplayName = "是否可以使用"))
    bool CanUse() const;

#pragma endregion
    // ========== 接口实现 ==========
    virtual void OnSelected_Implementation() override;
    virtual void OnInteract_Implementation() override;
    virtual bool IsInteractable_Implementation() const override;
    virtual void OnUnselected_Implementation() override;

#pragma region chapter8

protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

    // UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Root")
    // TObjectPtr<USceneComponent> Root;
    //
    // // 静态网格体
    // UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "Mesh")
    // TObjectPtr<UStaticMeshComponent> Mesh;

public:
    // Called every frame
    virtual void Tick(float DeltaTime) override;
};
