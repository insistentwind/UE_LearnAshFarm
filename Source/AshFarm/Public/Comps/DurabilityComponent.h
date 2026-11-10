// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DurabilityComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDurabilityChanged, float, Durability);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UDurabilityComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    // Sets default values for this component's properties
    UDurabilityComponent();
    // =====================
    // 委托
    // =====================
    UPROPERTY(BlueprintAssignable, Category = "耐久度", meta = (DisplayName = "即将损坏事件"))
    FOnDurabilityChanged OnCritical;

    UPROPERTY(BlueprintAssignable, Category = "耐久度", meta = (DisplayName = "已损坏事件"))
    FOnDurabilityChanged OnBroken;

protected:
    // Called when the game starts
    virtual void BeginPlay() override;

    // 所属的Actor
    AActor* Onwer;

public:
    // Called every frame
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "耐久度",
              meta = (DisplayName = "最大耐久度", ClampMin = "0", ClampMax = "100"))
    float MaxDurability = 100.0f; // 最大耐久度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "耐久度", meta = (DisplayName = "当前耐久度"))
    float CurrentDurability = 50.0f; // 当前耐久度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "耐久度",
              meta = (DisplayName = "耐久度危险提醒阈值", ClampMin = "0", ClampMax = "100"))
    float CriticalThreshold = 10.0f; // 耐久度危险提醒阈值

    // 每次使用消耗的耐久度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "耐久度",
              meta = (DisplayName = "每次使用消耗的耐久度", ClampMin = "0", ClampMax = "100"))
    float DurabilityPerUse = 5.0f;

    UFUNCTION(BlueprintCallable, Category = "耐久度", meta = (DisplayName = "是否损坏"))
    bool IsBroken() const
    {
        return CurrentDurability <= 0.0f;
    }

    UFUNCTION(BlueprintCallable, Category = "耐久度", meta = (DisplayName = "受到伤害"))
    void TakeDamage(float DamageAmount = 5.0f);

    UFUNCTION(BlueprintCallable, Category = "耐久度", meta = (DisplayName = "设置耐久度"))
    void SetDurability(float Durability)
    {
        CurrentDurability = FMath::Clamp(Durability, 0.0f, MaxDurability);
    }

    UFUNCTION(BlueprintCallable, Category = "耐久度", meta = (DisplayName = "是否即将损坏"))
    bool IsCritical() const
    {
        return CurrentDurability <= CriticalThreshold;
    }
};
