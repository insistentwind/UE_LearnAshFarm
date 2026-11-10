// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/AutoWateringComponent.h"
#include "Actors/PlantBed.h"
#include "AshFarm.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Inventory/WaterTank.h"
#include "UObject/ConstructorHelpers.h"

// Sets default values for this component's properties
UAutoWateringComponent::UAutoWateringComponent() {
  // Set this component to be initialized when the game starts, and to be ticked
  // every frame.  You can turn these features off to improve performance if you
  // don't need them.
  PrimaryComponentTick.bCanEverTick = true;

  PrimaryComponentTick.TickInterval = 0.5f;

  Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("自动浇水网格体"));
  Mesh->SetupAttachment(this);
  ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(
      TEXT("/Game/PolygonFarm/Meshes/Props/"
           "SM_Prop_LetterBox_01.SM_Prop_LetterBox_01"));
  if (!MeshAsset.Succeeded()) {
    UE_LOG(LogTemp, Error, TEXT("自动浇水组件: 加载网格资产失败"));
    MeshAsset = ConstructorHelpers::FObjectFinder<UStaticMesh>(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
  }
  Mesh->SetStaticMesh(MeshAsset.Object);
  // 设置位置
  Mesh->SetRelativeLocation(FVector(50.f, 50.f, 0.f));
  // ...
}

// Called when the game starts
void UAutoWateringComponent::BeginPlay() {
  Super::BeginPlay();

  if (!IsValid(WaterSource)) {
    UE_LOG(A_LogAshFarm, Error, TEXT("开始自动查询水箱组件"));
    for (TActorIterator<AWaterTank> It(GetWorld()); It; ++It) {
      WaterSource = *It;
      break; // 绑定第一个找到的水箱
    }
    if (IsValid(WaterSource)) {
      UE_LOG(A_LogAshFarm, Error, TEXT("自动浇水组件: 已成功绑定水箱组件"));
    } else {
      UE_LOG(A_LogAshFarm, Error,
             TEXT("自动浇水组件: 请确保场景中至少有一个WaterTank"));
      return;
    }
  }
  if (!IsValid(GetOwner())) {
    UE_LOG(A_LogAshFarm, Error, TEXT("自动浇水组件未绑定拥有者Actor"));
    return;
  }
  OwnerActor = Cast<APlantBed>(GetOwner());

  // ...
}

// Called every frame
void UAutoWateringComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction) {
  Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

  if (!bEnabled || !IsValid(OwnerActor)) {
    return;
  }

  float CurrentMoisture = OwnerActor->Moisture;
  if (bEnabled && CurrentMoisture <= MoistureThreshold) {
    // 检查水箱是否有足够的水
    if (!IsValid(WaterSource)) {
      if (!bLastFailed) {
        bLastFailed = true;
        UE_LOG(A_LogAshFarm, Error, TEXT("自动浇水组件未绑定水箱组件"));
      }
      return;
    }
    if (WaterSource->ResourceInventory.FindRef(EResourcesType::Water) <=
        WaterAmountPerTick) {
      if (bLastFailed == false) {
        bLastFailed = true;
        UE_LOG(A_LogAshFarm, Warning,
               TEXT("自动浇水组件: 水箱的水量不足本次浇水"));
      }
      return;
      // ...
    }
    float WaterTakeAmount = FMath::Min(
        WaterAmountPerTick,
        WaterSource->ResourceInventory.FindRef(EResourcesType::Water));
    WaterSource->RemoveResource(EResourcesType::Water, WaterTakeAmount);
    OwnerActor->ReceiveMoisture(WaterTakeAmount);

    bLastFailed = false;
  }
  bLastFailed = false;
}
