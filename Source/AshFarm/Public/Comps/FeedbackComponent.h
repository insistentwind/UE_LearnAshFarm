// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NiagaraSystem.h"
#include "Components/ActorComponent.h"
#include "FeedbackComponent.generated.h"

#pragma region 音效配置资产
/**
 * 音效配置资产
 */
UCLASS(BlueprintType, meta = (DisplayName = "反馈配置资产"))
class ASHFARM_API UFeedbackDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "音效配置", meta = (DisplayName = "音效映射"))
    TMap<FName, TSoftObjectPtr<USoundBase>> SoundMap;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "粒子系统配置", meta = (DisplayName = "粒子系统映射"))
    TMap<FName, TSoftObjectPtr<UNiagaraSystem>> EffectMap;

    UFUNCTION(BlueprintCallable, Category = "音效配置", meta = (DisplayName = "获取音效"))
    USoundBase* GetSound(FName EventName) const;

    UFUNCTION(BlueprintCallable, Category = "粒子系统配置", meta = (DisplayName = "获取粒子系统"))
    UNiagaraSystem* GetEffect(FName EventName) const;

    UFUNCTION(BlueprintCallable, Category = "粒子系统配置", meta = (DisplayName = "检查是否有粒子系统"))
    bool HasEffect(FName EventName) const
    {
        return EffectMap.Contains(EventName);
    };

    UFUNCTION(BlueprintCallable, Category = "音效配置")
    bool HasSound(FName EventName) const
    {
        return SoundMap.Contains(EventName);
    };
};

#pragma endregion

#pragma region 音效组件
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UFeedbackComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    // Sets default values for this component's properties
    UFeedbackComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "反馈配置资产", meta = (DisplayName = "反馈配置资产"))
    TObjectPtr<UFeedbackDataAsset> FeedbackConfig = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "音频", meta = (DisplayName = "音量倍增器"))
    float VolumeMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "音频", meta = (DisplayName = "音高倍增器"))
    float PitchMultiplier = 1.0f;

    UFUNCTION(BlueprintCallable, Category = "音频", meta = (DisplayName = "播放音效"))
    void PlaySound(FName EventName);

    UFUNCTION(BlueprintCallable, Category = "音频", meta = (DisplayName = "在指定位置播放音效"))
    void PlaySoundAtLocation(FName EventName, FVector Location);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "粒子系统", meta = (DisplayName = "粒子系统缩放倍增器"))
    float ScaleMultiplier = 5.0f;

    UFUNCTION(BlueprintCallable, Category = "粒子系统", meta = (DisplayName = "生成粒子系统"))
    void SpawnEffect(FName EventName, FVector Location, FRotator Rotation);

    UFUNCTION(BlueprintCallable, Category = "粒子系统", meta = (DisplayName = "生成粒子系统并附加到组件"))
    void SpawnEffectAttached(FName EventName, USceneComponent* AttachTo, FName SocketName);
    // 按照事件名停止所有活跃的Niagara粒子系统。返回值表示是否成功停止了至少一个粒子系统。
    UFUNCTION(BlueprintCallable, Category = "粒子系统", meta = (DisplayName = "停止粒子系统"))
    void StopEffect(FName EventName);

protected:
    // Called when the game starts
    virtual void BeginPlay() override;

    TObjectPtr<AActor> OwnerActor = nullptr;

    // 已加载的音效映射
    TMap<FName, USoundBase*> LoadedSoundMap;

    // 已加载的粒子系统映射
    TMap<FName, UNiagaraSystem*> LoadedEffectMap;

    // 缓存的Niagara系统组件映射
    TMap<FName, TArray<TObjectPtr<UNiagaraComponent>>> ActiveEffectMap;

public:
    // Called every frame
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;
};
