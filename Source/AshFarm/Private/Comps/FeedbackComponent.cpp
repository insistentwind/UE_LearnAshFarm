// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/FeedbackComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h" // 生成 Niagara 的核心工具库
#include "NiagaraComponent.h"       // Niagara 组件本身
#include "NiagaraSystem.h"          // Niagara System 资产类型
#include "AshFarm.h"
#include "Scalability.h"

#pragma region 反馈配置资产
USoundBase* UFeedbackDataAsset::GetSound(FName EventName) const
{
    const TSoftObjectPtr<USoundBase> SoundPtr = SoundMap.FindRef(EventName);
    if (!SoundPtr.IsNull()) // IsValid()用来判断资源是否加载成功，IsNull用来判断资源是否为空，未加载的资源是空的
    {
        return SoundPtr.LoadSynchronous();
    }
    return nullptr;
}

UNiagaraSystem* UFeedbackDataAsset::GetEffect(FName EventName) const
{
    const TSoftObjectPtr<UNiagaraSystem> EffectPtr = EffectMap.FindRef(EventName);
    if (!EffectPtr.IsNull()) // IsValid()用来判断资源是否加载成功，IsNull用来判断资源是否为空，未加载的资源是空的
    {

        return EffectPtr.LoadSynchronous();
    }
    return nullptr;
}

// Sets default values for this component's properties
UFeedbackComponent::UFeedbackComponent()
{
    // Set this component to be initialized when the game starts, and to be ticked
    // every frame.  You can turn these features off to improve performance if you
    // don't need them.
    PrimaryComponentTick.bCanEverTick = true;

    // ...
}

// Called when the game starts
void UFeedbackComponent::BeginPlay()
{
    Super::BeginPlay();

    // ConfigAsset 通过组件的“反馈配置资产”属性指定，无需再次获取或转换。
    // ...

    OwnerActor = GetOwner();
    if (OwnerActor == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: 没有找到所有者Actor."));
        return;
    }

    if (FeedbackConfig == nullptr)
    {
        // 进行加载
        FeedbackConfig =
            LoadObject<UFeedbackDataAsset>(nullptr, TEXT("/Game/0_/Config/DA_FeedbackConfig.DA_FeedbackConfig"));
        if (FeedbackConfig == nullptr)
        {
            UE_LOG(A_LogAshFarm, Error, TEXT("FeedbackComponent: 加载数据资源失败."));
        }
        else
        {
            UE_LOG(A_LogAshFarm, Log, TEXT("FeedbackComponent: 加载数据资源成功."));
        }
    }
}

// Called every frame
void UFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                       FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // ...
}

void UFeedbackComponent::PlaySound(FName EventName)
{
    if (FeedbackConfig == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: FeedbackConfig is null."));
        return;
    }

    // 先检查是否已加载音效
    TObjectPtr<USoundBase> Sound = LoadedSoundMap.FindRef(EventName);
    if (Sound == nullptr)
    {
        Sound = FeedbackConfig->GetSound(EventName);
        if (!Sound)
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: 未找到音效配置事件 '%s' 未找到音效."),
                   *EventName.ToString());
            return;
        }
        LoadedSoundMap.Add(EventName, Sound);
    }
    UGameplayStatics::PlaySoundAtLocation(OwnerActor->GetWorld(), Sound, OwnerActor->GetActorLocation(),
                                          VolumeMultiplier, PitchMultiplier);
}

void UFeedbackComponent::PlaySoundAtLocation(FName EventName, FVector Location)
{
    if (FeedbackConfig == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: FeedbackConfig is null."));
        return;
    }

    // 先检查是否已加载音效
    TObjectPtr<USoundBase> Sound = LoadedSoundMap.FindRef(EventName);
    if (Sound == nullptr)
    {
        Sound = FeedbackConfig->GetSound(EventName);
        if (!Sound)
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: 未找到音效配置事件 '%s' 未找到音效."),
                   *EventName.ToString());
            return;
        }
        LoadedSoundMap.Add(EventName, Sound);
    }
    UGameplayStatics::PlaySoundAtLocation(OwnerActor->GetWorld(), Sound, Location, VolumeMultiplier, PitchMultiplier);
}

void UFeedbackComponent::SpawnEffect(FName EventName, FVector Location, FRotator Rotation)
{
    if (FeedbackConfig == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: FeedbackConfig is null."));
        return;
    }

    if (FeedbackConfig->GetEffect(EventName) == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: 未找到粒子系统配置事件 '%s' 未找到粒子系统."),
               *EventName.ToString());
        return;
    }
    TObjectPtr<UNiagaraSystem> Effect = LoadedEffectMap.FindRef(EventName);
    if (Effect == nullptr)
    {
        Effect = FeedbackConfig->GetEffect(EventName);
        if (!Effect)
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: 未找到粒子系统配置事件 '%s' 未找到粒子系统."),
                   *EventName.ToString());
            return;
        }
        LoadedEffectMap.Add(EventName, Effect);
    }
    // 在世界位置生成（一次性/循环均可）
    UNiagaraComponent* SpawnedComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
        OwnerActor->GetWorld(), Effect, Location, Rotation, ScaleMultiplier * FVector::OneVector, true, true,
        ENCPoolMethod::AutoRelease // 使用对象池
    );

    if (SpawnedComp)
    {
        // 缓存已生成的Niagara组件
        ActiveEffectMap.FindOrAdd(EventName).Add(SpawnedComp);
    }
}

void UFeedbackComponent::SpawnEffectAttached(FName EventName, USceneComponent* AttachTo, FName SocketName)
{
    if (FeedbackConfig == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: FeedbackConfig is null."));
        return;
    }

    if (FeedbackConfig->GetEffect(EventName) == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: 未找到粒子系统配置事件 '%s' 未找到粒子系统."),
               *EventName.ToString());
        return;
    }
    if (AttachTo == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: AttachTo is null."));
        return;
    }

    TObjectPtr<UNiagaraSystem> Effect = LoadedEffectMap.FindRef(EventName);
    if (Effect == nullptr)
    {
        Effect = FeedbackConfig->GetEffect(EventName);
        if (!Effect)
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: 未找到粒子系统配置事件 '%s' 未找到粒子系统."),
                   *EventName.ToString());
            return;
        }
        LoadedEffectMap.Add(EventName, Effect);
    }
    // 在世界位置生成（一次性/循环均可）
    UNiagaraComponent* SpawnedComp =
        UNiagaraFunctionLibrary::SpawnSystemAttached(Effect, AttachTo, SocketName, FVector::ZeroVector,
                                                     FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true, true,
                                                     ENCPoolMethod::AutoRelease // 使用对象池
        );

    if (SpawnedComp)
    {
        // 缓存已生成的Niagara组件
        ActiveEffectMap.FindOrAdd(EventName).Add(SpawnedComp);
    }
}

void UFeedbackComponent::StopEffect(FName EventName)
{
    TArray<TObjectPtr<UNiagaraComponent>> ActiveEffects = ActiveEffectMap.FindRef(EventName);
    if (ActiveEffects.IsEmpty())
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("FeedbackComponent: 没有找到活跃的粒子系统组件，无法停止."));
        return;
    }
    for (UNiagaraComponent* Effect : ActiveEffects)
    {
        if (Effect && Effect->IsActive())
        {
            Effect->Deactivate();
        }
    }
    ActiveEffects.Empty(); // 清空已停止的粒子系统组件列表
    UE_LOG(A_LogAshFarm, Log, TEXT("FeedbackComponent: 成功停止了事件 '%s' 的粒子系统."), *EventName.ToString());
}
