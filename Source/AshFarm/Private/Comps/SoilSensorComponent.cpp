// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/SoilSensorComponent.h"
#include "AshFarm.h"
#include "Comps/StateTagComponent.h"
#include "DrawDebugHelpers.h"
#include "Actors/PlantBed.h"

// Sets default values for this component's properties
USoilSensorComponent::USoilSensorComponent() {
  // Set this component to be initialized when the game starts, and to be ticked
  // every frame.  You can turn these features off to improve performance if you
  // don't need them.
  PrimaryComponentTick.bCanEverTick = true;

  PrimaryComponentTick.TickInterval = 1.0f;

  // ...
}

// Called when the game starts
void USoilSensorComponent::BeginPlay() {
  Super::BeginPlay();

  if (!IsValid(GetOwner())) {
    UE_LOG(LogTemp, Error, TEXT("SoilSensorComponent: Owner is not valid"));
    return;
  } else if (!bEnabled) {
    UE_LOG(LogTemp, Warning,
           TEXT("SoilSensorComponent: Component is disabled"));
    return;
  } else if (!GetOwner()->IsA<APlantBed>()) {
    UE_LOG(LogTemp, Error,
           TEXT("SoilSensorComponent: Owner is not a PlantBed"));
    return;
  }
  OwnerActor = Cast<APlantBed>(GetOwner());
  // ...
}

// Called every frame
void USoilSensorComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction) {
  Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

  // 热重载后重新取得真实 Owner；关闭或初始化失败时不读取种植床。
  OwnerActor = Cast<APlantBed>(GetOwner());
  if (!bEnabled || !IsValid(OwnerActor)) {
    return;
  }

  if (!IsSoilHealthy()) {
    // 添加状态标签
    if (UStateTagComponent *StateTagComp =
            GetOwner()->FindComponentByClass<UStateTagComponent>()) {
      if (StateTagComp->HasTag(FName(TEXT("IgnoreAlarm")))) {
        return;
      }
    }
    FString StatusReport = GetStatusReport();
    DrawDebugString(GetWorld(),
                    OwnerActor->GetActorLocation() + FVector(0, 0, 50),
                    *StatusReport, nullptr, FColor::Green, 1.f, true);
  }
  // ...
}

FString USoilSensorComponent::GetStatusReport() const {

  if (!IsValid(OwnerActor)) {
    return FString("SoilSensorComponent: Owner is not valid");
  }

  FString Report = FString::Printf(
      TEXT("【土壤传感器】种植床 %s | 湿度:%.2f[%s] | "
           "肥力:%.2f[%s] | 辐射:%.2f[%s] | 毒性:%.2f[%s]"),
      *OwnerActor->GetName(), OwnerActor->GetSoilMoisture(),
      OwnerActor->GetSoilMoisture() >= MoistureMin ? TEXT("正常")
                                                   : TEXT("偏低"),
      OwnerActor->GetSoilFertility(),
      OwnerActor->GetSoilFertility() >= FertilityMin ? TEXT("正常")
                                                     : TEXT("偏低"),
      OwnerActor->GetRadiationLevel(),
      OwnerActor->GetRadiationLevel() <= RadiationMax ? TEXT("正常")
                                                      : TEXT("偏高"),
      OwnerActor->GetSoilToxicity(),
      OwnerActor->GetSoilToxicity() <= ToxicityMax ? TEXT("正常")
                                                   : TEXT("偏高"));

  return Report;
}

bool USoilSensorComponent::IsSoilHealthy() const {
  if (!IsValid(OwnerActor)) {
    UE_LOG(LogTemp, Error, TEXT("SoilSensorComponent: Owner is not valid"));
    return false;
  }

  bool bMoistureHealthy = OwnerActor->GetSoilMoisture() >= MoistureMin;
  bool bFertilityHealthy = OwnerActor->GetSoilFertility() >= FertilityMin;
  bool bRadiationHealthy = OwnerActor->GetRadiationLevel() <= RadiationMax;
  bool bToxicityHealthy = OwnerActor->GetSoilToxicity() <= ToxicityMax;

  return bMoistureHealthy && bFertilityHealthy && bRadiationHealthy &&
         bToxicityHealthy;
}
