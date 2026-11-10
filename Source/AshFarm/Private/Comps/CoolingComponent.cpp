// Fill out your copyright notice in the Description page of Project Settings.
#include "Comps/CoolingComponent.h"
#include "AshFarm.h"

// Sets default values for this component's properties
UCoolingComponent::UCoolingComponent() {
  // Set this component to be initialized when the game starts, and to be ticked
  // every frame.  You can turn these features off to improve performance if you
  // don't need them.
  PrimaryComponentTick.bCanEverTick = true;

  PrimaryComponentTick.TickInterval = 0.5f; // 降低tick频率

  // ...
}

// Called when the game starts
void UCoolingComponent::BeginPlay() {
  Super::BeginPlay();

  // 缓存拥有者
  if (!IsValid(GetOwner())) {
    UE_LOG(A_LogAshFarm, Warning, TEXT("冷却组件: OwnerActor 为空"));
    return;
  }
  OwnerActor = GetOwner();

  // ...
}

// Called every frame
void UCoolingComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction) {
  Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

  // 自然散热
  if (CurrentHeat > 0.f && bEnableCooling) {
    // todo 等待添加冷却功能
    CurrentHeat = FMath::Clamp(CurrentHeat - CoolDownRate * DeltaTime, 0,
                               MaxHeat); // 每帧冷却热量
    if (bOverHeat && CurrentHeat <= 0.f) {
      bOverHeat = false;
      UE_LOG(A_LogAshFarm, Warning,
             TEXT("冷却组件：手压井ID：%s，冷却完成，设备已恢复正常"),
             *OwnerActor->GetName());
    }
  }
}

float UCoolingComponent::AddHeat() {
  CurrentHeat += HeatPerUse;
  CurrentHeat = FMath::Clamp(CurrentHeat, 0.f, MaxHeat);
  if (CurrentHeat >= MaxHeat) {
    bOverHeat = true;
    UE_LOG(A_LogAshFarm, Warning,
           TEXT("冷却组件：手压井ID：%s过热，请等候冷却"),
           *OwnerActor->GetName());
  }
  return CurrentHeat;
}

float UCoolingComponent::GetHeatPercentage() const {
  ensure(MaxHeat > 0.f);
  return (float)CurrentHeat / (float)MaxHeat;
}
