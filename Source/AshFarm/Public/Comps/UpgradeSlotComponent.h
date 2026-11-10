// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Comps/InstallRule.h"
#include "UpgradeSlotComponent.generated.h"

class AInventory;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UUpgradeSlotComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    // Sets default values for this component's properties
    UUpgradeSlotComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "升级槽位", meta = (DisplayName = "已安装的升级组件"))
    TArray<UActorComponent*> UpgradeComponents;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "升级槽位", meta = (DisplayName = "最大槽位数"))
    int32 MaxSlots = 2; // 组件最大槽位数

    UFUNCTION(BlueprintCallable, Category = "升级槽位", meta = (DisplayName = "安装升级"))
    bool InstallUpgrade(TSubclassOf<UActorComponent> UpgradeClass);

    UFUNCTION(BlueprintCallable, Category = "升级槽位", meta = (DisplayName = "卸载升级"))
    bool UnistallUpgrade(UActorComponent* Component);

    UFUNCTION(BlueprintCallable, Category = "升级槽位", meta = (DisplayName = "是否可以安装升级"))
    bool CanInstall(TSubclassOf<UActorComponent> UpgradeClass);

protected:
    // Called when the game starts
    virtual void BeginPlay() override;

    // 组件安装规则数据表
    static TObjectPtr<UDataTable> InstallRuleDataTable;

public:
    TObjectPtr<AActor> OwnerActor; // 拥有者Actor指针

    TArray<TObjectPtr<AInventory>> InventoryList; // 库存指针列表

    TMap<EResourcesType, int32> ResourceCounts; // 安装消耗

    TSet<TSubclassOf<UActorComponent>> IncompatibleWith; // 不兼容的升级组件类

    // 加载组件安装规则数据表
    void LoadRuleDataTable();

    // 从组件安装规则数据表加载组件安装规则
    void LoadFromRuleDataTable();

    // 组件安装规则缓存
    TMap<TSubclassOf<UActorComponent>, FInstallRule> InstallRuleCache;

    // 在数据表中找到该组件匹配的行
    const FInstallRule* FindInstallRule(TSubclassOf<UActorComponent> UpgradeClass) const;

    UFUNCTION(BlueprintCallable, Category = "交互|组件安装", meta = (DisplayName = "是否可以安装组件"))
    bool CanInstallByDataTable(TSubclassOf<UActorComponent> UpgradeClass, AActor* Target) const;

    // 检查组件安装兼容性
    bool CheckCompatibility(TSubclassOf<UActorComponent> UpgradeClass, const FInstallRule& Rule) const;

    bool CheckCost(const FInstallRule& Rule) const;

    // 扣除组件安装消耗
    UFUNCTION(BlueprintCallable, Category = "交互|组件安装", meta = (DisplayName = "扣除组件安装消耗"))
    void DeductCost(const FInstallRule& Rule) const;

public:
    // Called every frame
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;
};
