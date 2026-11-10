// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProgressBarComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UProgressBarComponent : public UActorComponent {
  GENERATED_BODY()

public:
  // Sets default values for this component's properties
  UProgressBarComponent();

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProgressBar",
            meta = (DisplayName = "最大进度值", ClampMin = 0.0f,
                    ClampMax = 1.0f))
  float CurrentProgress = 0.0f; // 当前进度值，范围为0.0到1.0

  float HeightOffset = 200.0f; // 进度条在世界中的高度偏移量

  FColor FullColor = FColor::Green;    // 进度条满时的颜色
  FColor EmptyColor = FColor::Red;     // 进度条空时的颜色
  FColor NormalColor = FColor::Yellow; // 进度条正常时的颜色

  UFUNCTION(BlueprintCallable, Category = "ProgressBar",
            meta = (DisplayName = "设置进度值"))
  void SetProgress(float Progress); // 设置进度值，范围为0.0到1.0

  UFUNCTION(BlueprintCallable, Category = "ProgressBar",
            meta = (DisplayName = "绘制进度条"))
  void DrawProgressBar(); // 绘制进度条

  UFUNCTION(BlueprintCallable, Category = "ProgressBar",
            meta = (DisplayName = "获取进度条颜色"))
  FColor GetCurrentColor();

  UFUNCTION(BlueprintCallable, Category = "ProgressBar",
            meta = (DisplayName = "绘制闪烁点"))
  void DrawFlashingDot();

protected:
  // Called when the game starts
  virtual void BeginPlay() override;

  TObjectPtr<AActor> OwnerActor; // 拥有者Actor指针

public:
  // Called every frame
  virtual void
  TickComponent(float DeltaTime, ELevelTick TickType,
                FActorComponentTickFunction *ThisTickFunction) override;
};
