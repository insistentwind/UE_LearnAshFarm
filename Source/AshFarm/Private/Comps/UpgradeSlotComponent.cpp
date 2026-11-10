// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/UpgradeSlotComponent.h"
#include "AshFarm.h"
#include "Inventory/Inventory.h"
#include "EngineUtils.h"
#include "Inventory/InventoryTypes.h"

TObjectPtr<UDataTable> UUpgradeSlotComponent::InstallRuleDataTable = nullptr;

// Sets default values for this component's properties
UUpgradeSlotComponent::UUpgradeSlotComponent()
{
    // Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these
    // features off to improve performance if you don't need them.
    PrimaryComponentTick.bCanEverTick = true;

    // ...
}

// Called when the game starts
void UUpgradeSlotComponent::BeginPlay()
{
    Super::BeginPlay();

    if (IsValid(GetOwner()) == false)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: OwnerActor 为空"));
        return;
    }
    OwnerActor = GetOwner();

    LoadRuleDataTable();
    LoadFromRuleDataTable();

    // 初始化所有仓库
    for (TActorIterator<AInventory> It(GetWorld()); It; ++It)
    {
        AInventory* Inventory = *It;
        if (Inventory)
        {
            InventoryList.Add(Inventory);
            UE_LOG(A_LogAshFarm, Log, TEXT("【升级槽位组件】: 找到仓库 %s"), *Inventory->GetName());
        }
    }
    // ...
}

// Called every frame
void UUpgradeSlotComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                          FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // ...
}

void UUpgradeSlotComponent::LoadRuleDataTable()
{
    InstallRuleDataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/0_/Comps/DT_InstallRule.DT_InstallRule"));
    if (!InstallRuleDataTable)
    {
        UE_LOG(A_LogAshFarm, Error, TEXT("无法加载组件安装规则数据表"));
    }
    else
    {
        UE_LOG(A_LogAshFarm, Log, TEXT("成功加载组件安装规则数据表"));
    }
}

// 构建组件安装规则缓存
void UUpgradeSlotComponent::LoadFromRuleDataTable()
{
    if (!InstallRuleDataTable)
    {
        UE_LOG(A_LogAshFarm, Error, TEXT("未加载组件安装规则数据表"));
        return;
    }
    InstallRuleCache.Reset();
    TArray<FName> RowNames = InstallRuleDataTable->GetRowNames();
    for (const auto& RowName : RowNames)
    {
        const FInstallRule* FoundRow =
            InstallRuleDataTable->FindRow<FInstallRule>(RowName, TEXT("LoadFromRuleDataTable"));
        if (FoundRow)
        {
            if (!FoundRow->ComponentClass)
            {
                UE_LOG(A_LogAshFarm, Warning, TEXT("组件安装规则 %s 未配置组件类，已跳过"), *RowName.ToString());
                continue;
            }
            InstallRuleCache.Add(FoundRow->ComponentClass, *FoundRow);
        }
        else
        {
            UE_LOG(A_LogAshFarm, Error, TEXT("未找到组件安装规则: %s"), *RowName.ToString());
        }
    }
}

const FInstallRule* UUpgradeSlotComponent::FindInstallRule(TSubclassOf<UActorComponent> CompClass) const
{
    if (!CompClass)
    {
        return nullptr;
    }
    for (const auto& Pair : InstallRuleCache)
    {
        if (Pair.Key != nullptr && CompClass->IsChildOf(Pair.Key))
        {
            UE_LOG(A_LogAshFarm, Log, TEXT("找到组件安装规则: %s"), *Pair.Key->GetName());
            return &Pair.Value;
        }
    }
    UE_LOG(A_LogAshFarm, Warning, TEXT("未找到组件安装规则: %s"), *CompClass->GetName());
    return nullptr;
}

bool UUpgradeSlotComponent::CanInstallByDataTable(TSubclassOf<UActorComponent> CompClass, AActor* Target) const
{
    const FInstallRule* InstallRule = FindInstallRule(CompClass);
    if (!InstallRule)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("未找到组件安装规则表: %s"), *CompClass->GetName());
        return false; // 没有找到默认可以通用安装所有组件
    }
    if (InstallRule->AllowedActorClasses.Num() == 0)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("组件安装规则表: %s 没有配置允许安装的Actor类，默认允许安装"),
               *CompClass->GetName());
        return true; // 没有配置允许安装的Actor类，默认允许安装
    }

    // 检查目标是否允许安装该组件
    bool bIsAllowed = false;
    for (const auto& AllowedClass : InstallRule->AllowedActorClasses)
    {
        if (Target->IsA(AllowedClass))
        {
            bIsAllowed = true;
            break;
        }
    }
    if (!bIsAllowed)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("目标 %s 不允许安装组件 %s"), *Target->GetName(), *CompClass->GetName());
        return false;
    }
    // 检查是否允许重复安装同类组件
    if (!InstallRule->bAllowDuplicate)
    {
        TArray<UActorComponent*> ExistingComponents;
        Target->GetComponents(CompClass, ExistingComponents);
        if (ExistingComponents.Num() > 0)
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("目标 %s 已经安装了组件 %s，且不允许重复安装"), *Target->GetName(),
                   *CompClass->GetName());
            return false;
        }
    }
    // 检查兼容性
    if (!CheckCompatibility(CompClass, *InstallRule))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("组件 %s 与%s不兼容"), *CompClass->GetName(), *Target->GetName());
        return false;
    }
    // 检查安装消耗
    if (!CheckCost(*InstallRule))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("组件 %s 安装消耗不足"), *CompClass->GetName());
        return false;
    }
    return true;
}

bool UUpgradeSlotComponent::CanInstall(TSubclassOf<UActorComponent> UpgradeClass)
{
    if (!IsValid(OwnerActor))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: OwnerActor 为空"));
        return false;
    }
    if (UpgradeClass == nullptr)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: UpgradeClass 为空"));
        return false;
    }
    else if (CanInstallByDataTable(UpgradeClass, OwnerActor) == false)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: 组件安装规则不允许安装该升级组件"));
        return false;
    }
    else if (UpgradeComponents.Num() >= MaxSlots)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: 升级槽位已满"));
        return false;
    }
    return true;
}

bool UUpgradeSlotComponent::InstallUpgrade(TSubclassOf<UActorComponent> UpgradeClass)
{
    if (!IsValid(UpgradeClass))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: UpgradeClass 为空"));
        return false;
    }
    if (!IsValid(OwnerActor))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: OwnerActor 为空"));
        return false;
    }
    if (!CanInstall(UpgradeClass))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: 无法安装升级组件 %s"), *UpgradeClass->GetName());
        return false;
    }
    UActorComponent* Component = OwnerActor->AddComponentByClass(UpgradeClass, false, FTransform::Identity, false);
    if (!IsValid(Component))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: 创建升级组件 %s 失败"), *UpgradeClass->GetName());
        return false;
    }
    UpgradeComponents.Add(Component);
    UE_LOG(A_LogAshFarm, Log, TEXT("【升级槽位组件】: 在 %s 安装 %s 成功，槽位 %d/%d"), *OwnerActor->GetName(),
           *Component->GetName(), UpgradeComponents.Num(), MaxSlots);
    // 扣除组件安装消耗
    DeductCost(*FindInstallRule(UpgradeClass));
    return true;
}

bool UUpgradeSlotComponent::UnistallUpgrade(UActorComponent* Component)
{
    if (!IsValid(Component))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: 卸载升级组件失败，Component 为空"));
        return false;
    }
    if (!IsValid(OwnerActor))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: 卸载升级组件失败，OwnerActor 为空"));
        return false;
    }

    // 开始判断是不是有这个组件
    int32 Index = UpgradeComponents.Find(Component);
    if (Index == INDEX_NONE)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: 卸载升级组件失败，未找到该组件"));
        return false;
    }
    UpgradeComponents.RemoveAt(Index);

    // 如果组件是场景组件，需要先分离在销毁组件
    if (TObjectPtr<USceneComponent> SceneComp = Cast<USceneComponent>(Component))
    {
        // 分离场景组件
        SceneComp->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    }
    Component->UnregisterComponent();
    Component->DestroyComponent();
    UE_LOG(A_LogAshFarm, Log, TEXT("【升级槽位组件】: 卸载升级组件 %s 成功"), *Component->GetName());
    return true;

    return false;
}

bool UUpgradeSlotComponent::CheckCompatibility(TSubclassOf<UActorComponent> UpgradeClass,
                                               const FInstallRule& Rule) const
{
    if (!IsValid(UpgradeClass))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("组件类无效!"));
        return false;
    }
    // 检查是否与已安装的升级组件不兼容
    // A. 新组件排斥已经安装的组件
    for (const auto& InstalledComp : UpgradeComponents)
    {
        if (!IsValid(InstalledComp))
        {
            continue;
        }
        if (Rule.IncompatibleWith.Contains(InstalledComp->GetClass()))
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("组件 %s 与已安装的组件 %s 不兼容"), *UpgradeClass->GetName(),
                   *InstalledComp->GetClass()->GetName());
            return false;
        }
    }

    // B. 已安装的组件排斥新组件
    for (const auto& InstalledComp : UpgradeComponents)
    {
        if (!IsValid(InstalledComp))
        {
            continue;
        }
        const FInstallRule* InstalledRule = FindInstallRule(InstalledComp->GetClass());
        if (InstalledRule && InstalledRule->IncompatibleWith.Contains(UpgradeClass))
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("已安装的组件 %s 与新组件 %s 不兼容"),
                   *InstalledComp->GetClass()->GetName(), *UpgradeClass->GetName());
            return false;
        }
    }
    return true;
}

bool UUpgradeSlotComponent::CheckCost(const FInstallRule& Rule) const
{

    TMap<EResourcesType, bool> Enough;
    // 检查是否有足够的资源
    for (const auto& [Type, Count] : Rule.InstallCosts)
    {
        Enough.Add(Type, false);
        for (const auto& Inventory : InventoryList)
        {
            if (Inventory && !Inventory->HasEnoughResources(Type, Count))
            {
                UE_LOG(A_LogAshFarm, Warning, TEXT("%s 资源 %s 不足，缺少: %d, 可用: %d"),
                       *GetNameSafe(Rule.ComponentClass), *UEnum::GetValueAsString(Type),
                       Count - Inventory->GetResourceAmount(Type), Inventory->GetResourceAmount(Type));
                continue;
            }
            else
            {
                Enough.Emplace(Type, true);
                break;
            }
        }
    }

    for (const auto& [Type, IsEnough] : Enough)
    {
        if (!IsEnough)
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("资源 %s 不足，无法安装组件 %s"), *UEnum::GetValueAsString(Type),
                   *GetNameSafe(Rule.ComponentClass));
            return false;
        }
    }
    return true;
}

// 扣除组件安装消耗
void UUpgradeSlotComponent::DeductCost(const FInstallRule& Rule) const
{
    if (InventoryList.Num() == 0)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("没有可用的库存，无法扣除组件安装消耗"));
        return;
    }

    for (const auto& [Type, Count] : Rule.InstallCosts)
    {
        for (const auto& Inventory : InventoryList)
        {
            if (Inventory && Inventory->HasEnoughResources(Type, Count))
            {
                Inventory->RemoveResource(Type, Count);
                UE_LOG(A_LogAshFarm, Log, TEXT("从库存 %s 扣除资源 %s 数量: %d"), *Inventory->GetName(),
                       *UEnum::GetValueAsString(Type), Count);
                break;
            }
        }
    }
}
