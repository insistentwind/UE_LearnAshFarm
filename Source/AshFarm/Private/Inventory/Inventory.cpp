// Fill out your copyright notice in the Description page of Project Settings.

#include "Inventory/Inventory.h"
#include "AshFarm.h"
#include "DrawDebugHelpers.h"

// Sets default values
AInventory::AInventory()
{
    // Set this actor to call Tick() every frame.  You can turn this off to
    // improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;
    //   FloatingTextComponent = CreateDefaultSubobject<UFloatingTextComponent>(
    //       TEXT("浮动文本组件")); // 创建浮动文本组件
    // Root、Mesh 和 CollisionBox 已由 ABuilding 创建并配置，子类直接复用。
}

// Called when the game starts or when spawned
void AInventory::BeginPlay()
{
    Super::BeginPlay();
}

// Called every frame
void AInventory::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // PrintResourcesInventory();
}

FString AInventory::GetResourceTypeText(EResourcesType ResourceType) const
{
    return StaticEnum<EResourcesType>()->GetDisplayNameTextByValue(static_cast<int64>(ResourceType)).ToString();
}

int32 AInventory::AddResource(EResourcesType ResourceType, int32 Amount)
{
    // 加一个入库前检查，看当前仓库是否接受该资源类型
    if (!AcceptedTypes.IsEmpty() && !AcceptedTypes.Contains(ResourceType))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("ActorId : %s AddResource: 仓库不接受资源类型: %s"), *GetNameSafe(this),
               *UEnum::GetValueAsString(ResourceType));
        return 0; // 仓库不接受该资源类型
    }

    if (Amount <= 0)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("AddResource: 无效的资源数量: %d"), Amount);
        return 0; // 无效的添加数量
    }
    // 限制数量不能超过最大数量
    // 从数组中找到第一个满足条件的数组
    const FResourcesConfig* Config = ResourcesConfigs.FindByPredicate([ResourceType](const FResourcesConfig& Config)
                                                                      { return Config.Type == ResourceType; });
    if (Config == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("AddResource: 未配置资源类型: %s"), *UEnum::GetValueAsString(ResourceType));
        return 0;
    }
    const int32 CurrentCount = FMath::Max(0, ResourceInventory.FindRef(ResourceType));
    // 仓库还能加入多少
    const int32 CanAddAmount = FMath::Min(Config->MaxCapacity - CurrentCount, Amount);
    if (CanAddAmount <= 0)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("AddResource: 仓库已满，无法添加资源: %s"),
               *UEnum::GetValueAsString(ResourceType));
        return 0; // 仓库已满，无法添加资源
    }
    const int32 NewCount = CurrentCount + CanAddAmount;
    ResourceInventory.Add(ResourceType, NewCount);

    if (NewCount > Config->LowThresholdPercent * Config->MaxCapacity)
    {
        // 触发资源恢复事件
        OnResourcesRestored.Broadcast(ResourceType);
    }

    UE_LOG(A_LogAshFarm, Log, TEXT("仓库 %s AddResource: 成功添加资源: %s, 数量: %d, 当前数量: %d"), *GetName(),
           *UEnum::GetValueAsString(ResourceType), CanAddAmount, NewCount);

    if (!IsValid(FloatingTextComponent))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("仓库ID：%s,未绑定浮动文本组件，无法显示添加资源信息"), *GetNameSafe(this));
        return CanAddAmount;
    }
    FloatingTextComponent->ShowText(
        FString::Printf(TEXT("添加资源: %s, 数量: %d"), *GetResourceTypeText(ResourceType), CanAddAmount),
        FColor::Yellow, 2.0f);
    return CanAddAmount;
}

int32 AInventory::RemoveResource(EResourcesType ResourceType, int32 Amount)
{

    // 检查资源数量是否低于数值
    const FResourcesConfig* Config = ResourcesConfigs.FindByPredicate([ResourceType](const FResourcesConfig& Config)
                                                                      { return Config.Type == ResourceType; });
    if (Config == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("RemoveResource: 未配置资源类型: %s"),
               *UEnum::GetValueAsString(ResourceType));
        return 0;
    }

    if (Amount <= 0)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("RemoveResource: 无效的资源数量: %d"), Amount);
        return 0; // 无效的移除数量
    }
    const int32* CurrentCount = ResourceInventory.Find(ResourceType);

    if (CurrentCount == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("RemoveResource: 仓库中没有资源: %s"),
               *UEnum::GetValueAsString(ResourceType));
        return 0; // 仓库中没有资源
    }
    // if (*CurrentCount < Amount)
    // {
    // 	UE_LOG(A_LogAshFarm, Warning, TEXT("RemoveResource: 仓库中资源数量不足:
    // %s, 需要移除数量: %d, 当前数量: %d"),
    // *UEnum::GetValueAsString(ResourceType), Amount, *CurrentCount); 	return
    // 0;
    // // 仓库中资源数量不足
    // }
    const int32 NewCount = *CurrentCount - Amount;
    if (NewCount > 0)
    {
        ResourceInventory.Add(ResourceType, NewCount);
    }
    else
    {
        ResourceInventory.Remove(ResourceType);
    }

    if (NewCount < Config->LowThresholdPercent * Config->MaxCapacity)
    {
        // 触发低库存事件
        OnResourcesLow.Broadcast(ResourceType, NewCount, Config->MaxCapacity);
    }

    UE_LOG(A_LogAshFarm, Log, TEXT("RemoveResource: 成功移除资源: %s, 数量: %d, 当前数量: %d"),
           *UEnum::GetValueAsString(ResourceType), Amount, NewCount);

    return NewCount;
}

int32 AInventory::GetResourceAmount(EResourcesType ResourceType) const
{
    return ResourceInventory.FindRef(ResourceType);
}

bool AInventory::HasEnoughResources(EResourcesType ResourceType, int32 Amount) const
{
    return Amount >= 0 && GetResourceAmount(ResourceType) >= Amount;
}

void AInventory::PrintResourcesInventory()
{

    FVector TextLocation = GetActorLocation() + FVector(0.f, 0.f, 100.f); // 在种植床上方100单位处显示文本

    FString PrintString = TEXT("===== 仓库资源===== \n");

    // auto 直接从默认值推导出类型 默认开始按照类型升序
    auto SortedInventory = GetSortedInventory();

    if (SortedInventory.IsEmpty())
    {
        PrintString += TEXT("仓库为空\n");
    }
    else
    {
        for (const auto& Pair : SortedInventory)
        {
            PrintString += FString::Printf(TEXT("%s: %d / %d\n"), *GetResourceTypeText(Pair.Key), Pair.Value,
                                           GetResourceCapacity(Pair.Key));
        }
    }
    DrawDebugString(GetWorld(), TextLocation, PrintString, nullptr, FColor::Green, 0.5f);
    return;
}

void AInventory::AddWater(int32 Amount)
{
    AddResource(EResourcesType::Water, Amount);
}

void AInventory::RemoveWater(int32 Amount)
{
    RemoveResource(EResourcesType::Water, Amount);
}

void AInventory::AddFertility(int32 Amount)
{
    AddResource(EResourcesType::Fertilizer, Amount);
}

void AInventory::RemoveFertility(int32 Amount)
{
    RemoveResource(EResourcesType::Fertilizer, Amount);
}

void AInventory::AddMultipleResources(const TArray<FResourceBundle>& Bundles)
{
    FString LogString = TEXT("AddMultipleResources: 【仓库】批量进货完成，成功处理资源:");
    for (const auto& Bundle : Bundles)
    {

        AddResource(Bundle.Type, Bundle.Count);
        LogString += FString::Printf(TEXT("【%s】数量: %d, "), *GetResourceTypeText(Bundle.Type), Bundle.Count);
    }
    LogString += TEXT("\n");
    UE_LOG(A_LogAshFarm, Warning, TEXT("%s"), *LogString);
    return;
}

void AInventory::UnlockPlantType(TSubclassOf<UPlantBase> PlantType)
{
    if (!PlantType)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("UnlockPlantType: 无效的种子类型: nullptr"));
        return;
    }
    if (UnlockedPlantTypes.Contains(PlantType))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("UnlockPlantType: 种子类型已解锁: %s"), *PlantType->GetName());
        return;
    }
    UnlockedPlantTypes.Add(PlantType);
    UE_LOG(A_LogAshFarm, Warning, TEXT("UnlockPlantType: 成功解锁种子类型: %s"), *PlantType->GetName());
}
bool AInventory::IsPlantTypeUnlocked(TSubclassOf<UPlantBase> PlantType) const
{
    if (!PlantType)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("IsPlantTypeUnlocked: 无效的种子类型: nullptr"));
        return false;
    }
    return UnlockedPlantTypes.Contains(PlantType);
}

TSet<TSubclassOf<UPlantBase>> AInventory::GetUnlockedPlantTypes()
{
    return UnlockedPlantTypes;
}

int32 AInventory::GetUnlockedPlantTypesCount() const
{
    return UnlockedPlantTypes.Num();
}

TArray<TPair<EResourcesType, int32>> AInventory::GetSortedInventory() const
{
    EInventorySortType SortType = CurrentSortType;
    TArray<TPair<EResourcesType, int32>> SortedInventory;
    // 将TMap转换为TArray

    for (const auto& Pair : ResourceInventory)
    {
        SortedInventory.Add(Pair);
    }

    switch (SortType)
    {
    case EInventorySortType::CountAscending:
        SortedInventory.Sort([] // 由于是内部变量进行比较，因此不需要捕获任何东西进去
                             (const TPair<EResourcesType, int32>& A, const TPair<EResourcesType, int32>& B)
                             { return A.Value < B.Value; });
        break;
    case EInventorySortType::CountDescending:
        SortedInventory.Sort([] // 由于是内部变量进行比较，因此不需要捕获任何东西进去
                             (const TPair<EResourcesType, int32>& A, const TPair<EResourcesType, int32>& B)
                             { return A.Value > B.Value; });
        break;
    case EInventorySortType::TypeAscending:
        SortedInventory.Sort([] // 由于是内部变量进行比较，因此不需要捕获任何东西进去
                             (const TPair<EResourcesType, int32>& A, const TPair<EResourcesType, int32>& B)
                             { return static_cast<uint8>(A.Key) < static_cast<uint8>(B.Key); });
        break;
    case EInventorySortType::TypeDescending:
        SortedInventory.Sort([] // 由于是内部变量进行比较，因此不需要捕获任何东西进去
                             (const TPair<EResourcesType, int32>& A, const TPair<EResourcesType, int32>& B)
                             { return static_cast<uint8>(A.Key) > static_cast<uint8>(B.Key); });
        break;
    default:
        break;
    }

    return SortedInventory;
}

int32 AInventory::GetResourceCapacity(EResourcesType ResourceType) const
{
    const FResourcesConfig* Config = ResourcesConfigs.FindByPredicate([ResourceType](const FResourcesConfig& Config)
                                                                      { return Config.Type == ResourceType; });
    if (!Config)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("GetResourceCapacity: 未配置资源类型: %s"),
               *UEnum::GetValueAsString(ResourceType));
        return 0;
    }
    return Config->MaxCapacity;
}

float AInventory::GetResourcePercentage(EResourcesType Type) const
{
    int32 Capacity = GetResourceCapacity(Type);
    if (Capacity == 0)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("GetResourcePercentage: 资源容量为0: %s"), *UEnum::GetValueAsString(Type));
        return 0.0f;
    }
    UE_LOG(A_LogAshFarm, Log,
           TEXT("GetResourcePercentage: 资源类型: %s, 当前数量: %d, 容量: %d, "
                "占比: %.2f%%"),
           *UEnum::GetValueAsString(Type), GetResourceAmount(Type), Capacity,
           static_cast<float>(ResourceInventory.FindRef(Type)) / Capacity * 100.0f);
    return static_cast<float>(ResourceInventory.FindRef(Type)) / Capacity;
}

TArray<EResourcesType> AInventory::GetLowStockResources(float ThresholdPercent) const
{
    TArray<EResourcesType> LowStockResources;
    FString LogString =
        FString::Printf(TEXT("GetLowStockResources: 仓库中低于阈值 %.2f%% 的资源类型:"), ThresholdPercent * 100.0f);
    // 获取仓库中的所有资源配置？
    for (auto& FResourcesConfig : ResourcesConfigs)
    {
        if (GetResourcePercentage(FResourcesConfig.Type) <= ThresholdPercent)
        {
            LogString += FString::Printf(TEXT("【%s】, "), *GetResourceTypeText(FResourcesConfig.Type));
            LowStockResources.Add(FResourcesConfig.Type);
        }
    }
    UE_LOG(A_LogAshFarm, Warning, TEXT("%s"), *LogString);
    return LowStockResources;
}

void AInventory::OnSelected_Implementation()
{ // 交互时打印资源库存
    Super::OnSelected_Implementation();
    PrintResourcesInventory();
}

void AInventory::OnInteract_Implementation()
{
    // TODO 第十一章，打开仓库面板
    Super::OnInteract_Implementation();
}
void AInventory::OnUnselected_Implementation()
{
    Super::OnUnselected_Implementation();
    // TODO 第十一章，关闭仓库面板
}
