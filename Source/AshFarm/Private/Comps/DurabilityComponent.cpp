// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/DurabilityComponent.h"
#include "AshFarm.h"

// Sets default values for this component's properties
UDurabilityComponent::UDurabilityComponent()
{
    // Set this component to be initialized when the game starts, and to be ticked
    // every frame.  You can turn these features off to improve performance if you
    // don't need them.
    PrimaryComponentTick.bCanEverTick = true;

    // ...
}

// Called when the game starts
void UDurabilityComponent::BeginPlay()
{
    Super::BeginPlay();

    Onwer = GetOwner();
    if (!IsValid(Onwer))
    {
        UE_LOG(A_LogAshFarm, Error, TEXT("耐久度组件所属的Actor无效"));
    }
    // ...
}

// Called every frame
void UDurabilityComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                         FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // ...
}

void UDurabilityComponent::TakeDamage(float DamageAmount)
{
    Onwer = GetOwner();
    if (!IsValid(Onwer))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("耐久度组件 %s 无有效拥有者，无法扣除耐久度"), *GetName());
        return;
    }
    if (DamageAmount <= 0.0f)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("耐久度组件所属的Actor: %s 受到的伤害值无效: %f"), *Onwer->GetName(),
               DamageAmount);
        return;
    }
    if (IsBroken())
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("耐久度组件所属的Actor: %s 已经损坏，无法再受到伤害"), *Onwer->GetName());
        return;
    }

    CurrentDurability = FMath::Clamp(CurrentDurability - DamageAmount, 0.0f, MaxDurability);

    if (IsCritical())
    {
        // 即将损坏，触发事件
        OnCritical.Broadcast(CurrentDurability);
    }

    if (CurrentDurability <= 0.0f)
    {
        // 已损坏，触发事件
        OnBroken.Broadcast(CurrentDurability);
    }
}
