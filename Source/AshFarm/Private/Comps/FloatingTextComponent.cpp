// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/FloatingTextComponent.h"
#include "AshFarm.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

// Sets default values for this component's properties
UFloatingTextComponent::UFloatingTextComponent()
{
    // Set this component to be initialized when the game starts, and to be ticked
    // every frame.  You can turn these features off to improve performance if you
    // don't need them.
    PrimaryComponentTick.bCanEverTick = true;

    // ...
}

// Called when the game starts
void UFloatingTextComponent::BeginPlay()
{
    Super::BeginPlay();
    if (IsValid(GetOwner()) == false)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("浮动文本组件: OwnerActor 为空"));
    }
    OwnerActor = GetOwner();
    // ...
}

// Called every frame
void UFloatingTextComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                           FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // ...
}

void UFloatingTextComponent::ShowText(const FString& Text, const FColor& Color, float Duration)
{
    // 显示时获取拥有者，避免依赖 BeginPlay 中可能尚未初始化或已失效的缓存。
    AActor* TargetActor = GetOwner();
    UWorld* World = GetWorld();
    if (!IsValid(TargetActor) || !IsValid(World))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【浮动文本组件】 %s: 拥有者或世界无效，跳过显示"), *GetNameSafe(this));
        return;
    }
    DrawDebugString(World, TargetActor->GetActorLocation() + FVector(0.f, 0.f, 100.f), Text, nullptr, Color, Duration);
}
