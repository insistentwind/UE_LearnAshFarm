// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "AutoWateringComponent.generated.h"

class APlantBed;
class AWaterTank;
class UStaticMeshComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UAutoWateringComponent : public USceneComponent {
  GENERATED_BODY()

public:
  // Sets default values for this component's properties
  UAutoWateringComponent();

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "网格体",
            meta = (DisplayName = "自动浇水网格体"))
  TObjectPtr<UStaticMeshComponent> Mesh; // 网格体组件
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动浇水",
            meta = (DisplayName = "是否启用"))
  bool bEnabled = true; // 是否启用自动浇水
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动浇水",
            meta = (DisplayName = "湿度阈值"))
  float MoistureThreshold = 20.f; // 湿度阈值，低于该值时自动浇水

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动浇水",
            meta = (DisplayName = "每次浇水量"))
  float WaterAmountPerTick = 1.f; // 每次tick浇水量

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动浇水",
            meta = (DisplayName = "水箱组件"))
  TObjectPtr<AWaterTank> WaterSource; // 连接到的水箱

protected:
  // Called when the game starts
  virtual void BeginPlay() override;

public:
  // Called every frame
  virtual void
  TickComponent(float DeltaTime, ELevelTick TickType,
                FActorComponentTickFunction *ThisTickFunction) override;

private:
  TObjectPtr<APlantBed> OwnerActor; // 拥有者Actor

  bool bLastFailed = false; // 上一次浇水是否失败
};
