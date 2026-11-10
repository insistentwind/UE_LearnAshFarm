// Fill out your copyright notice in the Description page of Project Settings.

#include "Actors/HandPump.h"

// Sets default values
AHandPump::AHandPump()
{
    // Set this actor to call Tick() every frame.  You can turn this off to
    // improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;
    // 使用 ABuilding 创建的公共组件，避免重复创建或覆盖继承的组件指针。
    // CreateDefaultSubobject 创建默认子对象, 只能构造函数中调用
    CoolingComponent = CreateDefaultSubobject<UCoolingComponent>(TEXT("冷却组件")); // 创建冷却组件

    // FloatingTextComponent = CreateDefaultSubobject<UFloatingTextComponent>(TEXT("浮点文本组件")); // 创建浮点文本组件
    CoolingProgressBarComponent =
        CreateDefaultSubobject<UProgressBarComponent>(TEXT("冷却进度条组件")); // 创建冷却进度条组件
}

// Called when the game starts or when spawned
void AHandPump::BeginPlay()
{
    Super::BeginPlay();

    ensureAlwaysMsgf(IsValid(DurabilityComponent), TEXT("手压井%s未绑定耐久度组件"), *DeviceID.ToString());
    ensureAlwaysMsgf(IsValid(CoolingComponent), TEXT("手压井%s未绑定冷却组件"), *DeviceID.ToString());
    ensureAlwaysMsgf(IsValid(FloatingTextComponent), TEXT("手压井%s未绑定浮点文本组件"), *DeviceID.ToString());
    ensureAlwaysMsgf(IsValid(CoolingProgressBarComponent), TEXT("手压井%s未绑定冷却进度条组件"), *DeviceID.ToString());

    ensure(MaxWater > 0.0f);                           // 确保最大水位大于0
    ensure(DurabilityComponent->MaxDurability > 0.0f); // 确保最大耐久度大于0
                                                       // 直接在运行时检测？因为是固定数值
}
// Called every frame
void AHandPump::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    float CurrentHeatPercent = CoolingComponent->GetHeatPercentage();
    CoolingProgressBarComponent->SetProgress(CurrentHeatPercent);
}

// bool AHandPump::IsBroken() const { return bIsBroken; }

bool AHandPump::IsPumping() const
{
    return bIsPumping;
}

bool AHandPump::CanUse() const
{
    // 检查散热组件是否存在
    if (!IsValid(CoolingComponent))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("手压井ID：%s,未绑定冷却组件，无法泵水"), *DeviceID.ToString());
        return false;
    }
    // 检查耐久度组件是否存在
    if (!IsValid(DurabilityComponent))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("手压井ID：%s,未绑定耐久度组件，无法泵水"), *DeviceID.ToString());
        return false;
    }
    if (!IsValid(Inventory))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("手压井ID：%s,未绑定仓库组件，无法泵水"), *DeviceID.ToString());
        return false;
    }
    if (DurabilityComponent->IsBroken())
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("手压井ID：%s已损坏，无法使用"), *DeviceID.ToString());
        return false;
    }
    if (CurrentWater >= MaxWater)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("手压井ID：%s水箱已满，无法使用"), *DeviceID.ToString());
        return false;
    }

    if (TObjectPtr<UStateTagComponent> StateTagComp = FindComponentByClass<UStateTagComponent>())
    {
        if (StateTagComp->HasTag(FName(TEXT("Frozen"))))
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("手压井ID：%s,已冻结，无法使用"), *DeviceID.ToString());
            return false;
        }
    }
    return true;
}
float AHandPump::PumpWater()
{

    // 泵水流程, 条件
    if (CanUse())
    {
        DryPumpCount = 0; // 重置干泵计数器

        // float LastWater = CurrentWater;
        // CurrentWater = FMath::Clamp(CurrentWater + AddWaterPerTime, 0.0f,
        // MaxWater);

        // 往inventory仓库水箱中添加水
        bIsPumping = true;
        CoolingComponent->SetEnableCooling(false); // 泵水时禁用自然散热

        int32 AddedWater = Inventory->AddResource(EResourcesType::Water, AddWaterPerTime);
        if (IsValid(FloatingTextComponent))
        {
            FloatingTextComponent->ShowText(FString::Printf(TEXT("泵水成功，泵水量: %d"), AddedWater), FColor::Yellow,
                                            2.0f);
        }
        else
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("手压井ID：%s,未绑定浮动文本组件，无法显示泵水信息"),
                   *DeviceID.ToString());
        }
        // 增加热量
        CoolingComponent->AddHeat();
        // Durability =
        //     FMath::Clamp(Durability - DurabilityPerPump, 0.0f, MaxDurability);
        // if (Durability <= DurabilityCriticalThreshold) {
        //   UE_LOG(A_LogAshFarm, Warning,
        //          TEXT("危险提醒：手压＃ID：%s , 耐久度为%.2f,
        //          低于预设阈值%.2f"), *DeviceID.ToString(), Durability,
        //          DurabilityCriticalThreshold);
        // }
        const float DurabilityBeforePump = DurabilityComponent->CurrentDurability;
        DurabilityComponent->TakeDamage(DurabilityPerPump);
        UE_LOG(A_LogAshFarm, Log,
               TEXT("水泵 %s：向水箱 %s 加水 %d，水箱库存 %d，耐久度 %.2f -> %.2f"),
               *GetName(), *GetNameSafe(Inventory.Get()), AddedWater,
               Inventory->GetResourceAmount(EResourcesType::Water),
               DurabilityBeforePump, DurabilityComponent->CurrentDurability);

        // 播放音效
        FeedbackComponent->PlaySound(FName(TEXT("手压井压水")));

        // 播放粒子特效
        FeedbackComponent->SpawnEffect(FName(TEXT("手压井压水")), GetActorLocation(), FRotator::ZeroRotator);
        if (DurabilityComponent->IsBroken())
        {
            UE_LOG(A_LogAshFarm, Error, TEXT("手压井ID：%s 已损坏，无法继续使用"), *DeviceID.ToString());
        }
        PumpCount++;
        // TCHAR*
        // 是一个宽字符类型，类似于char*，用于表示Unicode字符串，这里只能用解引用传入fname？为什么，因为声明中要求是指针类型，而c++中的string是基于char*的，所以这里只能用解引用传入fname
        // GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green,
        // 								 FString::Printf(TEXT("手压井ID:
        // %s,当前水位: %.2f"), *DeviceID.ToString(), CurrentWater));
        bIsPumping = false;
        CoolingComponent->SetEnableCooling(true); // 泵水完成后启用自然散热
        return AddedWater;                        // 返回实际泵水量
    }
    else
    {
        // 空泵判断

        FString Message = FString::Printf(TEXT("手压井ID：%s，"), *DeviceID.ToString());

        DryPumpCount++;
        if (CurrentWater >= MaxWater)
        {
            Message += FString::Printf(TEXT("水箱已满，无法泵水，当前水位: %.2f"), CurrentWater);
        }
        else
        {
            Message += TEXT("当前水泵不可用");
        }

        if (DryPumpCount >= Hand_Pump::MAX_DRY_PUMP_COUNT)
        {
            Message += FString::Printf(TEXT("别再压了，手柄要断了！"));
        }

        UE_LOG(A_LogAshFarm, Warning, TEXT("%s"), *Message);
    }
    return 0.0f; // 水泵损坏或水箱已满，无法泵水
}

float AHandPump::GetWaterPercentage() const
{
    // 被除数不能为0，否则严重错误

    return (CurrentWater / MaxWater) * 100.0f;
}

float AHandPump::GetDurabilityPercentage() const
{
    return (DurabilityComponent->CurrentDurability / DurabilityComponent->MaxDurability) * 100.0f;
}

bool AHandPump::FixPump()
{
    if (DurabilityComponent->IsBroken())
    {
        if (RepairTimeLeft <= 0)
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("水泵ID: %s已报废，不能修复"), *DeviceID.ToString());
            return false;
        }

        if (CurrentWater >= Hand_Pump::MIN_WATER_FOR_REPAIR)
        { // 意思是要用水量去修复耐久
            CurrentWater = FMath::Clamp(CurrentWater - Hand_Pump::MIN_WATER_FOR_REPAIR, 0.0f, MaxWater);
            // 修复水泵，clamp检测
            DurabilityComponent->SetDurability(DurabilityComponent->MaxDurability *
                                               Hand_Pump::REPAIR_RESTORE_PERCENT); // 修复耐久度

            // todo 耗材修复
            RepairTimeLeft--;
            UE_LOG(A_LogAshFarm, Warning, TEXT("水泵ID: %s已修复，当前耐久度为%.2f, 剩余修复次数:%d"),
                   *DeviceID.ToString(), DurabilityComponent->CurrentDurability, RepairTimeLeft);
            return true; // 返回是否修复成功`
        }
        else
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("水泵ID: %s水位不足以修复，请先补充水位"), *DeviceID.ToString());
        }
        return false;
    }
    else
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("水泵ID: %s未损坏，无需修复"), *DeviceID.ToString());
    }
    return false; // 返回是否修复成功
}

void AHandPump::TestRepair()
{
    FixPump();
}

float AHandPump::TakeWater(float WaterAmount)
{
    // 取水，检查amount，水泵剩余水量
    // 情况，如果剩余量小于要求量？
    // 这里能用ensure或者check吗？
    // 不能，因为ensure是编译时检查，check是运行时检查
    if (WaterAmount <= 0.f)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("水泵ID：%s, 取水量必须大于0"), *DeviceID.ToString());
        return 0.f;
    }
    // 设备坏了
    if (DurabilityComponent->IsBroken())
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("水泵ID：%s, 设备损坏，无法取水"), *DeviceID.ToString());
        return 0.f;
    }
    // 水箱空了需要补水？看似没必要，但是对应的提示有用
    if (CurrentWater <= 0.f)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("水泵ID：%s, 水箱空了，请先补充水位"), *DeviceID.ToString());
        return 0.f;
    }

    float AvaliableWater = CurrentWater - Hand_Pump::MIN_WATER_FOR_REPAIR; // 可用水量，保留修复水位

    // 水位保底，防止无法修复
    if (CurrentWater <= Hand_Pump::MIN_WATER_FOR_REPAIR)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("水泵ID：%s, 取水量过大，为防止剩余水位不足以修复, 无法取水"),
               *DeviceID.ToString());
        return 0.0f; // 直接不让取水得了
    }
    float BeforeWater = CurrentWater;
    CurrentWater = FMath::Clamp(CurrentWater - FMath::Min(WaterAmount, AvaliableWater), 0.f, MaxWater);
    GEngine->AddOnScreenDebugMessage(
        -1, 5.f, FColor::Blue,
        FString::Printf(TEXT("手压井ID: %s,当前水位: %.2f"), *DeviceID.ToString(), CurrentWater));
    UE_LOG(A_LogAshFarm, Warning, TEXT("手压井ID: %s,当前水位: %.2f"), *DeviceID.ToString(), CurrentWater);
    return BeforeWater - CurrentWater;
}

void AHandPump::Maintain()
{
    bool bDidSmothing = false;

    FString Report = FString::Printf(TEXT("工人巡视维护水泵ID: %s,当前水位: %.2f,当前耐久度: %.2f"),
                                     *DeviceID.ToString(), CurrentWater, DurabilityComponent->CurrentDurability);

    if (DurabilityComponent->IsBroken())
    {
        bDidSmothing = true;
        if (CurrentWater < Hand_Pump::MIN_WATER_FOR_REPAIR)
        {
            Report += TEXT(", 水位不足以修复，请先补充水位");
            UE_LOG(A_LogAshFarm, Error, TEXT("水位不足以修复，请先补充水位"));
            // todo 直接返回
            return;
        }
        else
        {
            FixPump();
            Report += TEXT(", 损坏已修复");
        }
    }

    // 耐久报警
    Report += FString::Printf(TEXT("当前剩余修复次数: %d"), RepairTimeLeft);

    if (DurabilityComponent->CurrentDurability <= DurabilityComponent->CriticalThreshold)
    {
        bDidSmothing = true;
        Report += FString::Printf(TEXT(", 耐久度危险提醒：当前耐久度为%.2f, 低于预设阈值%.2f"),
                                  DurabilityComponent->CurrentDurability, DurabilityComponent->CriticalThreshold);
    }

    if (CurrentWater < Hand_Pump::MIN_WATER_FOR_REPAIR)
    {
        bDidSmothing = true;
        // 应该是自动泵水一次？
        while (CurrentWater < Hand_Pump::MIN_WATER_FOR_REPAIR)
        {
            const float WaterBeforePump = CurrentWater;
            const float AddedWater = PumpWater();
            if (AddedWater <= 0.f || CurrentWater <= WaterBeforePump)
            {
                UE_LOG(A_LogAshFarm, Warning,
                       TEXT("水泵 %s 维护补水未增加本地水量，停止循环；泵出的水存入绑定仓库"), *GetName());
                break;
            }
        }

        Report += CurrentWater >= Hand_Pump::MIN_WATER_FOR_REPAIR
                      ? TEXT(", 已补足本地水位到阈值以上")
                      : TEXT(", 本地水位仍不足，自动补水已停止");
    }

    if (bDidSmothing)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("%s"), *Report);
    }
    else
    {
        UE_LOG(A_LogAshFarm, Warning,
               TEXT("工人巡视维护水泵ID: %s,当前水位: %.2f,当前耐久度: "
                    "%.2f,一切正常"),
               *DeviceID.ToString(), CurrentWater, DurabilityComponent->CurrentDurability);
    }

    return;
}

void AHandPump::OnSelected_Implementation()
{
    // 选中时打印状态
    Super::OnSelected_Implementation();
    FVector TextLocation = GetActorLocation() + FVector(0.f, 0.f, 100.f); // 在水泵上方100单位处显示文本

    // 显示冷却温度

    // 选中时打印耐久度
    FString Info = FString::Printf(TEXT("手压井ID: %s\n水泵本地水量: %.2f\n绑定水箱: %s\n水箱水量: %d\n当前耐久度: "
                                        "%.2f\n泵水次数: %d\n剩余修复次数: %d"),
                                   *DeviceID.ToString(), CurrentWater, *GetNameSafe(Inventory.Get()),
                                   IsValid(Inventory) ? Inventory->GetResourceAmount(EResourcesType::Water) : 0,
                                   DurabilityComponent->CurrentDurability,
                                   PumpCount, RepairTimeLeft);
    DrawDebugString(GetWorld(), TextLocation, Info, nullptr, FColor::Green, 3.f);
}

// 每次泵完水之后都调用这个判断一下是否过热？
// 需要解除过热状态

void AHandPump::OnInteract_Implementation()
{
    // 交互时泵水
    if (IsInteractable_Implementation())
    {
        PumpWater();
    }
    else
    {
        FVector TextLocation = GetActorLocation() + FVector(0.f, 0.f, 100.f); // 在水泵上方100单位处显示文本
        FString PrintString = FString::Printf(TEXT("手压井已损坏ID: %s\n当前耐久度: %.2f\n"), *DeviceID.ToString(),
                                              DurabilityComponent->CurrentDurability);

        DrawDebugString(GetWorld(), TextLocation, *PrintString, nullptr, FColor::Green, 2.f);
    }
}

bool AHandPump::IsInteractable_Implementation() const
{
    Super::IsInteractable_Implementation();
    // 如果水泵损坏，则不可交互
    if (DurabilityComponent->IsBroken())
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("手压井%s已损坏，无法交互"), *DeviceID.ToString());
        return false;
    }
    else if (CoolingComponent->bOverHeat)
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("手压井%s已过热，无法交互"), *DeviceID.ToString());
        return false;
    }
    return true;
}

void AHandPump::OnUnselected_Implementation()
{
    Super::OnUnselected_Implementation();
}
