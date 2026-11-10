// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GreenhouseComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UGreenhouseComponent : public USceneComponent {
  GENERATED_BODY()

public:
  // Sets default values for this component's properties
  UGreenhouseComponent();

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "网格体",
            meta = (DisplayName = "玻璃帐篷"))
  TObjectPtr<UStaticMeshComponent> Mesh;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "交互",
            meta = (DisplayName = "是否启用"))
  bool bEnabled = true;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "交互",
            meta = (DisplayName = "湿度损失率降低百分比", ClampMin = "0.0",
                    ClampMax = "1.0"))
  float MoistureLossReductionRate = 0.5f; // 湿度损失率降低百分比

protected:
  // Called when the game starts
  virtual void BeginPlay() override;

public:
  // Called every frame
  virtual void
  TickComponent(float DeltaTime, ELevelTick TickType,
                FActorComponentTickFunction *ThisTickFunction) override;
};
