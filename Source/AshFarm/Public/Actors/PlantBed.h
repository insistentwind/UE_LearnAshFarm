// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
#include "AshFarm.h"
#include "PlantBedTypes.h"
#include "Building/Building.h"
#include "Interfaces/Interactable.h"
#include "Comps/ProgressBarComponent.h"
#include "Comps/SoilSensorComponent.h"
#include "Plants/PlantBase.h"
#include "PlantBed.generated.h"
// UENUM(BlueprintType)
// enum class ECropType : uint8
// {
//   None UMETA(DisplayName = "无"),
//   Wheat UMETA(DisplayName = "小麦"),
//   Corn UMETA(DisplayName = "玉米")
// };

UCLASS(ClassGroup = "AshFarm|种植系统")
class ASHFARM_API APlantBed : public ABuilding
{
    GENERATED_BODY()
    // 公共可被外部函数调用
public:
    // Sets default values for this actor's properties
    // constructor
    APlantBed();
    // 析构函数
    ~APlantBed();

    // 邻居种植床
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "种植", meta = (DisplayName = "邻居种植床"))
    TSet<TObjectPtr<APlantBed>> NeighborBeds; // 邻居种植床
    // 目前种植的作物类型
    UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "种植", meta = (DisplayName = "当前作物"))
    TObjectPtr<UPlantBase> CurrentPlant; // 当前作物
    // 属性 土壤肥力
    // 如果要在蓝图中编辑，需要加上UPROPERTY,注册到反射系统
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "土壤", meta = (DisplayName = "土壤肥力"))
    // 编辑边界，蓝图是否可修改，归类
    float SoilFertility = PlantBedDefaults::DEFAULT_SOIL_FERTILITY;
    // 获取土壤肥力
    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "获取土壤肥力"))
    float GetSoilFertility() const;

    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "获取土壤湿度"))
    float GetSoilMoisture() const
    {
        return Moisture;
    }
    // 设置土壤肥力
    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "设置土壤肥力"))
    void SetSoilFertility(float Fertility);

    UPROPERTY(VisibleAnyWhere, BlueprintReadOnly, Category = "土壤", meta = (DisplayName = "土壤类型"))
    ESoilType SoilType; // 土壤类型

    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "获取土壤类型文本"))
    FString GetSoilTypeText() const; // 获取土壤类型文本
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "土壤", meta = (DisplayName = "土壤湿度"))
    float Moisture = PlantBedDefaults::DEFAULT_SOIL_MOISTURE; // 土壤湿度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "土壤", meta = (DisplayName = "土壤温度"))
    float Temperature = 25.f; // 土壤温度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "土壤", meta = (DisplayName = "土壤辐射水平"))
    float RadiationLevel = 0.0f; // 土壤辐射水平

    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "获取土壤辐射水平"))
    float GetRadiationLevel() const
    {
        return RadiationLevel;
    }
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "土壤", meta = (DisplayName = "土壤毒性水平"))
    float Toxicity = 0.f; // 土壤毒性水平
    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "获取土壤毒性水平"))
    float GetSoilToxicity() const
    {
        return Toxicity;
    }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "土壤", meta = (DisplayName = "最大土壤肥力"))
    float MaxSoilFertility = PlantBedDefaults::SOIL_MAX_FERTILITY; // 最大土壤肥力
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "土壤", meta = (DisplayName = "最大土壤湿度"))
    float MaxMoisture = PlantBedDefaults::MAX_SOIL_MOISTURE; // 最大土壤湿度

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "土壤", meta = (DisplayName = "土壤湿度损失速度"))
    float MoistureLossPerSecond = PlantBedDefaults::DEFAULT_SOIL_MOISTURE_PER_SECOND; // 土壤湿度损失速度

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "种植床", meta = (DisplayName = "种植床ID"))
    int32 BedID = 0; // 种植床ID

    UFUNCTION(BlueprintCallable, Category = "种植床", meta = (DisplayName = "获取所有种植床实例的数量"))
    static int32 GetTotalPlantBeds(); // 获取所有种植床的数量

#pragma region 土壤状态

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "土壤", meta = (DisplayName = "土壤状态"))
    ESoilQuality SoilQuality = ESoilQuality::Normal; // 土壤质量
    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "植物生长速度"))
    float GetGrowthSpeed() const; // 获取生长速度

    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "获取土壤质量文本"))
    FString GetSoilQualityText() const; // 获取土壤质量文本

    // 蓝图构造函数， 每次修改实例时都会实时调用
    virtual void OnConstruction(const FTransform& Transform) override; // 构造函数

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "种植床", meta = (DisplayName = "种植床状态转移次数"))
    int32 TransitionCount = 0;

    // 种植评估函数
    // UFUNCTION(BlueprintCallable, Category = "种植床",
    //           meta = (DisplayName = "评估种植"))
    // FString EvaluatePlanting(ECropType CropType) const; // 评估种植

#pragma endregion
    // ========== 接口实现 ==========
    virtual void OnSelected_Implementation() override;
    virtual void OnInteract_Implementation() override;

    UFUNCTION(BlueprintCallable, Category = "种植床", meta = (DisplayName = "种植作物"))
    void ReceiveMoisture(float Amount); // 接收水分

    UFUNCTION(BlueprintCallable, Category = "种植床", meta = (DisplayName = "接收肥力"))
    void ReceiveFertility(float Amount); // 接收肥力
#pragma region chapter8

#pragma endregion chapter8
    // 保护成员变量和函数，只有子类和本类可以访问， 重点区别是子类调用
protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;
    //  // 组件不需要暴露给其他函数
    //  UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Root")
    //  TObjectPtr<USceneComponent> Root;
    //
    //  // 静态网格体
    //  UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "Mesh")
    //  TObjectPtr<UStaticMeshComponent> Mesh;
    //
    // // 设置碰撞
    // UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "Collision")
    // TObjectPtr<UBoxComponent> CollisionBox;

    // 静态网格体
    UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "Mesh", meta = (DisplayName = "植物网格体"))
    TObjectPtr<UStaticMeshComponent> PlantMesh;

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "更新植物网格体"))
    void UpdatePlantMesh(); // 更新植物网格体

    void UpdateSoilQuality(); // 更新土壤质量, 由于是给tick调用，直接不公开就行

    // 根据土壤类型获得流失速率
    // 分状态耗水
    UFUNCTION(BlueprintCallable, Category = "土壤", meta = (DisplayName = "获取土壤湿度流失速率"))
    void GetMoistureLoss();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "组件", meta = (DisplayName = "进度条组件"))
    TObjectPtr<UProgressBarComponent> ProgressBarComponent; // 进度条

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "组件", meta = (DisplayName = "土壤传感器组件"))
    TObjectPtr<USoilSensorComponent> SoilSensorComponent; // 土壤传感器组件

public:
    // Called every frame
    virtual void Tick(float DeltaTime) override;
    // 土壤肥力变化函数，植物生长会消耗土壤肥力， 蓝图中不需要用

    // Called when the game ends
    virtual void EndPlay(const EEndPlayReason::Type EndReason) override;

#pragma region 课后挑战5

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "用户手动清除死亡植物"))
    void ClearDeadPlant(); // 清除死亡植物

    // todo 这里返回空，但是可能需要返回收获数量和植物类型，存入背包
    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "用户手动收获植物"))
    void Harvest();

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "初始化邻居种植床"))
    void InitNeighborBeds(); // 初始化邻居种植床

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "打印种植床状态"))
    void PrintState(); // 打印种植床状态

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "设置土壤每秒耗水速度"))
    void SetMoistureLossPerSecond(float DeltaTime); // 设置土壤每秒耗水速度

#pragma endregion 课后挑战5

#pragma region 植物成熟事件 chapter10

    // =================
    // 植物成熟事
    // =================
    UFUNCTION(BlueprintCallable, Category = "植物|成熟事件", meta = (DisplayName = "植物成熟事件处理函数"))
    void OnPlantMatured(UPlantBase* Plant); // 植物成熟事件处理函数

    UFUNCTION(BlueprintCallable, Category = "植物|功能", meta = (DisplayName = "清除植物"))
    void ClearPlant(); // 清除植物

#pragma endregion 植物成熟事件 chapter10

private:
    static int32 TotalPlantBeds; // 记录所有种植床的数量

    static int32 PlantBedIDCounter; // 记录种植床的数量，用于生成唯一ID
};
