// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "AutoFertilityComponent.generated.h"

class APlantBed;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UAutoFertilityComponent : public USceneComponent {
  GENERATED_BODY()

public:
  // Sets default values for this component's properties
  UAutoFertilityComponent();

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动施肥",
            meta = (DisplayName = "每次tick施肥量"))
  float FertilityAmountPerTick = 1.f; // 每次tick施肥量

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动施肥",
            meta = (DisplayName = "肥力阈值，低于该值时自动施肥"))
  float FertilityThreshold = 20.f; // 肥力阈值，低于该值时自动施肥
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动施肥",
            meta = (DisplayName = "内部存储的肥料量"))
  float InternalStorage = 20.f; // 内部存储的肥料量
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动施肥",
            meta = (DisplayName = "最大肥料量", ClampMin = "0.0",
                    ClampMax = "100.00"))
  float MaxInternalStorage = 100.f; // 内部存储的最大肥料量

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "自动施肥",
            meta = (DisplayName = "拥有者Actor"))
  TObjectPtr<class APlantBed> OwnerActor; // 拥有者Actor

protected:
  // Called when the game starts
  virtual void BeginPlay() override;

public:
  // Called every frame
  virtual void
  TickComponent(float DeltaTime, ELevelTick TickType,
                FActorComponentTickFunction *ThisTickFunction) override;

  UFUNCTION(BlueprintCallable, Category = "自动施肥",
            meta = (DisplayName = "补充肥料量"))
  void Refill(float Amount); // 补充肥料量
};
