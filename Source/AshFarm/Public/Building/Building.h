// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/Interactable.h"
#include "Components/BoxComponent.h"
#include "Comps/FeedbackComponent.h"
#include "Comps/StateTagComponent.h"
#include "Comps/DurabilityComponent.h"
#include "Comps/FloatingTextComponent.h"
#include "Comps/HighLightComponent.h"
#include "Building.generated.h"

class UUpgradeSlotComponent;

UCLASS(ClassGroup = "AshFarm|建筑系统") class ASHFARM_API ABuilding : public AActor, public IInteractable
{
    GENERATED_BODY()

public:
    // Sets default values for this actor's properties
    ABuilding();

protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintCallable, Category = "耐久度", meta = (DisplayName = "耐久度即将损坏"))
    void OnCriticalDurability(float Durability);

    UFUNCTION(BlueprintCallable, Category = "耐久度", meta = (DisplayName = "耐久度已损坏"))
    void OnBroken(float Durability);

    UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "基本组件", DisplayName = "根组件")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "基本组件", DisplayName = "网格组件")
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "基本组件", DisplayName = "碰撞盒组件")
    TObjectPtr<UBoxComponent> CollisionBox;

    UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "基本组件", DisplayName = "种植点组件")
    TObjectPtr<USceneComponent> PlantingPoint;

    UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "基本组件", DisplayName = "高亮组件")
    TObjectPtr<UHighLightComponent> HighLightComponent; // 高亮组件

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "组件", meta = (DisplayName = "音效组件"))
    TObjectPtr<UFeedbackComponent> FeedbackComponent; // 音效组件

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "组件", meta = (DisplayName = "状态标签组件"))
    TObjectPtr<UStateTagComponent> StateTagComponent; // 状态标签组件

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "组件", meta = (DisplayName = "升级槽位组件"))
    TObjectPtr<UUpgradeSlotComponent> UpgradeSlotComponent; // 升级槽位组件

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "组件", meta = (DisplayName = "耐久度组件"))
    TObjectPtr<UDurabilityComponent> DurabilityComponent; // 耐久度组件

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "组件", meta = (DisplayName = "浮动文本组件"))
    TObjectPtr<UFloatingTextComponent> FloatingTextComponent; // 浮动文本组件

    virtual void OnSelected_Implementation() override;

    virtual void OnInteract_Implementation() override;

    virtual void OnUnselected_Implementation() override;

public:
    // Called every frame
    virtual void Tick(float DeltaTime) override;
};
