// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CoolingComponent.generated.h"

// 蓝图可生成组件  冷却组件
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UCoolingComponent : public UActorComponent {
  GENERATED_BODY()

public:
  // Sets default values for this component's properties
  UCoolingComponent();

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "冷却组件",
            meta = (DisplayName = "是否启用"))
  bool bEnabled = true;

  // 设置是否启用
  UFUNCTION(BlueprintCallable, Category = "冷却组件",
            meta = (DisplayName = "设置是否启用"))
  void SetEnabled(bool bInEnabled) { bEnabled = bInEnabled; }

  // 是否启用自然散热

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "冷却组件",
            meta = (DisplayName = "是否启用自然散热"))
  bool bEnableCooling = true;

  // 设置是否启用自然散热
  UFUNCTION(BlueprintCallable, Category = "冷却组件",
            meta = (DisplayName = "设置是否启用自然散热"))
  void SetEnableCooling(bool Enable) { bEnableCooling = Enable; }

#pragma region 冷却参数
  UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category = "水箱状态",
            meta = (DisplayName = "最大热量"))
  int32 MaxHeat = 100;
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
            meta = (DisplayName = "当前热量"))
  int32 CurrentHeat = 0;
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
            meta = (DisplayName = "是否过热"))
  bool bOverHeat = false;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
            meta = (DisplayName = "冷却率"))
  float CoolDownRate = 15.f; // 冷却率

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "水箱状态",
            meta = (DisplayName = "热量每使用量"))
  float HeatPerUse = 25.f; // 每使用一次添加的热量

  UFUNCTION(BlueprintCallable, Category = "手压井功能",
            meta = (DisplayName = "获取当前热量百分比"))
  float GetHeatPercentage() const;

  UFUNCTION(BlueprintCallable, Category = "手压井功能",
            meta = (DisplayName = "添加热量"))
  float AddHeat();

#pragma endregion

protected:
  // Called when the game starts
  virtual void BeginPlay() override;

  // 缓存拥有者
  TObjectPtr<AActor> OwnerActor; // 拥有者Actor指针

public:
  // Called every frame
  virtual void
  TickComponent(float DeltaTime, ELevelTick TickType,
                FActorComponentTickFunction *ThisTickFunction) override;
};
