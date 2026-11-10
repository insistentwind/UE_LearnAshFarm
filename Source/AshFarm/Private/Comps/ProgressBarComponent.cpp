// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/ProgressBarComponent.h"
#include "DrawDebugHelpers.h"

// Sets default values for this component's properties
UProgressBarComponent::UProgressBarComponent() {
  // Set this component to be initialized when the game starts, and to be ticked
  // every frame.  You can turn these features off to improve performance if you
  // don't need them.
  PrimaryComponentTick.bCanEverTick = true;

  // ...
}

// Called when the game starts
void UProgressBarComponent::BeginPlay() {
  Super::BeginPlay();

  // ...
}

// Called every frame
void UProgressBarComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction) {
  Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
  if (CurrentProgress >= 1.0f)
    DrawFlashingDot();
  DrawProgressBar();

  // ...
}
void UProgressBarComponent::DrawFlashingDot() {
  // GetWorld()->GetTimeSeconds() 游戏从启动到现在过了多少秒（比如 125.7 秒）
  // FMath::Fmod(125.7f, 1.0f)    对 1.0 浮点数取模 → 只保留小数部分 → 0.7
  // 回忆之前的整数求余，10 % 3 = 1
  // Fmod就是浮点数求余，125.7 除以 1.0，余多少？余0.7
  // 0.7f < 0.5f                  false → 这一帧不闪
  if (CurrentProgress < 1.f)
    return;
  bool bFlash = FMath::Fmod(GetWorld()->GetTimeSeconds(), 1.0f) < 0.5f;
  if (bFlash) {
    DrawDebugPoint(GetWorld(),
                   GetOwner()->GetActorLocation() +
                       FVector(0, 0, HeightOffset), // 在世界中绘制点
                   10.0f,                           // 点的大小
                   FColor::Red,                     // 点的颜色
                   false,                           // 是否持续显示
                   0.5f                             // 持续时间，-1表示永久显示
    );
  }
}

void UProgressBarComponent::SetProgress(float Progress) {
  CurrentProgress = FMath::Clamp(Progress, 0.0f, 1.0f);
}

FColor UProgressBarComponent::GetCurrentColor() {
  if (CurrentProgress >= 0.8f) {
    return FullColor;
  } else if (CurrentProgress <= 0.2f) {
    return EmptyColor;
  } else {
    return NormalColor;
  }
}
// TODO : 等待实现进度条
void UProgressBarComponent::DrawProgressBar() {
  DrawDebugString(
      GetWorld(),
      GetOwner()->GetActorLocation() +
          FVector(0, 0, HeightOffset), // 在世界中绘制字符串
      FString::Printf(TEXT("进度条: %.2f%%"), CurrentProgress * 100.0f),
      nullptr,           // 不附加到任何Actor
      GetCurrentColor(), // 字符串颜色
      0.1f               // 持续时间，-1表示永久显示
  );
}