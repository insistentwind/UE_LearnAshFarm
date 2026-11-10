// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Plants/PlantBase.h"
#include "Interfaces/Interactable.h"
#include "Components/BoxComponent.h"
#include "Inventory/InventoryTypes.h"
#include "Building/Building.h"
#include "Inventory.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnResourcesLow, EResourcesType, ResourceType, int32, CurrentAmount,
                                               int32, MaxCapacity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnResourcesRestored, EResourcesType, ResourceType);

UCLASS()
class ASHFARM_API AInventory : public ABuilding
{
    GENERATED_BODY()

public:
    // ============================
    // 检查资源广播警告低于阈值
    // ============================
    UPROPERTY(BlueprintAssignable, Category = "资源信息", meta = (DisplayName = "资源低于阈值事件"))
    FOnResourcesLow OnResourcesLow;
    UPROPERTY(BlueprintAssignable, Category = "资源信息", meta = (DisplayName = "资源恢复事件"))
    FOnResourcesRestored OnResourcesRestored;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "可接受的资源类型集合")
    TSet<EResourcesType> AcceptedTypes; // 可接受的资源类型集合

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "资源配置表")
    TArray<FResourcesConfig> ResourcesConfigs;

    // 资源数量映射
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "资源仓库")
    TMap<EResourcesType, int32> ResourceInventory;

    // 已经解锁的种子类型
    // 这个TSubclassOf<UPlantBase>表示可以存储UPlantBase及其子类的类型，是类而不是实例对象
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "解锁的种子类型")
    TSet<TSubclassOf<UPlantBase>> UnlockedPlantTypes;

public:
    // Sets default values for this actor's properties
    AInventory();

    // 仓库功能

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "添加资源")
    int32 AddResource(EResourcesType ResourceType, int32 Amount);

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "移除资源")
    int32 RemoveResource(EResourcesType ResourceType, int32 Amount);

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "获取资源数量")
    int32 GetResourceAmount(EResourcesType ResourceType) const;

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "检查资源是否足够")
    bool HasEnoughResources(EResourcesType ResourceType, int32 Amount) const;

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "获取资源类型文本")
    FString GetResourceTypeText(EResourcesType ResourceType) const;

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "打印资源库存")
    void PrintResourcesInventory();

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "添加水")
    void AddWater(int32 Amount);

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "移除水")
    void RemoveWater(int32 Amount);

    // 资源功能
    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "添加肥料")
    void AddFertility(int32 Amount);

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "移除肥料")
    void RemoveFertility(int32 Amount);

    UFUNCTION(BlueprintCallable, Category = "仓库", meta = (DisplayName = "批量添加"))
    void AddMultipleResources(const TArray<FResourceBundle>& Bundles);

    // 解锁一个新的种子类型
    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "解锁种子类型")
    void UnlockPlantType(TSubclassOf<UPlantBase> PlantType);

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "获取解锁的种子类型")
    TSet<TSubclassOf<UPlantBase>> GetUnlockedPlantTypes();

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "检查种子类型是否解锁")
    bool IsPlantTypeUnlocked(TSubclassOf<UPlantBase> PlantType) const;

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "获取解锁的种子类型数量")
    int32 GetUnlockedPlantTypesCount() const;

    // ============= 排序函数 ============

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "资源信息", DisplayName = "当前排序方式")
    EInventorySortType CurrentSortType = EInventorySortType::TypeAscending;

    // UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName =
    // "获取排序后的资源库存")
    // 这里Tpair在蓝图中是没有这个类型的，因此不能公开到蓝图中
    TArray<TPair<EResourcesType, int32>> GetSortedInventory() const;

    UFUNCTION(BlueprintCallable, Category = "资源信息", DisplayName = "获取资源容量")
    int32 GetResourceCapacity(EResourcesType ResourceType) const;

    UFUNCTION(BlueprintCallable, Category = "仓库", meta = (DisplayName = "获取资源占比"))
    float GetResourcePercentage(EResourcesType Type) const;

    UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "仓库", meta = (DisplayName = "获取低库存资源"))
    TArray<EResourcesType> GetLowStockResources(float ThresholdPercent = 0.2f) const;

#pragma endregion
    // ========== 接口实现 ==========
    virtual void OnSelected_Implementation() override;
    virtual void OnInteract_Implementation() override;
    virtual void OnUnselected_Implementation() override;
#pragma region chapter8
protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

    // UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "资源信息",
    // DisplayName = "根组件") TObjectPtr<USceneComponent> Root;
    //
    // UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "资源信息",
    // DisplayName = "网格组件") TObjectPtr<UStaticMeshComponent> Mesh;
    //
    // UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "资源信息",
    // DisplayName = "碰撞盒组件") TObjectPtr<UBoxComponent> CollisionBox;

    //   UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "资源信息",
    //             DisplayName = "浮动文本组件")
    //   TObjectPtr<UFloatingTextComponent> FloatingTextComponent;

public:
    // Called every frame
    virtual void Tick(float DeltaTime) override;
};
