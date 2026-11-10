// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SoilSensorComponent.generated.h"

class APlantBed;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API USoilSensorComponent : public USceneComponent {
  GENERATED_BODY()

public:
  // Sets default values for this component's properties
  USoilSensorComponent();

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil Sensor",
            meta = (DisplayName = "湿度下限"))
  float MoistureMin = 0.2f;
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil Sensor",
            meta = (DisplayName = "肥料下限"))
  float FertilityMin = 30.f;
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil Sensor",
            meta = (DisplayName = "辐射上限"))
  float RadiationMax = 0.f;
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil Sensor",
            meta = (DisplayName = "毒度上限"))
  float ToxicityMax = 0.f;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil Sensor",
            meta = (DisplayName = "是否启用"))
  bool bEnabled = true;

protected:
  // Called when the game starts
  virtual void BeginPlay() override;

  UPROPERTY(Transient)
  TObjectPtr<APlantBed> OwnerActor;

public:
  // Called every frame
  virtual void
  TickComponent(float DeltaTime, ELevelTick TickType,
                FActorComponentTickFunction *ThisTickFunction) override;

  UFUNCTION(BlueprintCallable, Category = "Soil Sensor",
            meta = (DisplayName = "获取状态报告"))
  FString GetStatusReport() const;

  UFUNCTION(BlueprintCallable, Category = "Soil Sensor",
            meta = (DisplayName = "判断土壤是否健康"))
  bool IsSoilHealthy() const;
};
