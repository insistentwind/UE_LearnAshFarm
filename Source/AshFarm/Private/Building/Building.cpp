// Fill out your copyright notice in the Description page of Project Settings.

#include "Building/Building.h"

#include "AshFarm.h"
#include "Comps/UpgradeSlotComponent.h"
#include "Components/BoxComponent.h"

// Sets default values
ABuilding::ABuilding()
{
    // Set this actor to call Tick() every frame.  You can turn this off to
    // improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("组件位置顶点"));
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("网格组件"));

    Mesh->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
    SetRootComponent(Root);

    PlantingPoint = CreateDefaultSubobject<USceneComponent>(TEXT("种植点"));
    PlantingPoint->AttachToComponent(Mesh, FAttachmentTransformRules::KeepRelativeTransform);
    PlantingPoint->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));

    CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));

    CollisionBox->AttachToComponent(Mesh, FAttachmentTransformRules::KeepRelativeTransform);

    CollisionBox->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));

    CollisionBox->SetBoxExtent(FVector(100.f));
    CollisionBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

    // 初始化组件信息
    HighLightComponent = CreateDefaultSubobject<UHighLightComponent>(TEXT("高亮组件")); // 创建高亮组件

    FeedbackComponent = CreateDefaultSubobject<UFeedbackComponent>(TEXT("音效组件")); // 创建音效组件

    StateTagComponent = CreateDefaultSubobject<UStateTagComponent>(TEXT("状态标签组件")); // 创建状态标签组件

    UpgradeSlotComponent = CreateDefaultSubobject<UUpgradeSlotComponent>(TEXT("升级槽位组件"));

    DurabilityComponent = CreateDefaultSubobject<UDurabilityComponent>(TEXT("耐久度组件")); // 创建耐久度组件

    FloatingTextComponent = CreateDefaultSubobject<UFloatingTextComponent>(TEXT("浮点文本组件")); // 创建浮点文本组件
}

// Called when the game starts or when spawned
void ABuilding::BeginPlay()
{
    Super::BeginPlay();

    // 兼容组件从子类迁移到父类后，旧蓝图实例保留的空引用。
    if (!IsValid(FloatingTextComponent))
    {
        FloatingTextComponent = FindComponentByClass<UFloatingTextComponent>();
        if (!IsValid(FloatingTextComponent))
        {
            FloatingTextComponent = Cast<UFloatingTextComponent>(
                AddComponentByClass(UFloatingTextComponent::StaticClass(), false, FTransform::Identity, false));
        }
        UE_LOG(A_LogAshFarm, Warning, TEXT("建筑 %s 恢复浮动文本组件引用：%s"),
               *GetName(), *GetNameSafe(FloatingTextComponent.Get()));
    }

    // 初始化耐久度组件
    DurabilityComponent->OnCritical.AddDynamic(this, &ABuilding::OnCriticalDurability);
    DurabilityComponent->OnBroken.AddDynamic(this, &ABuilding::OnBroken);
}

// Called every frame
void ABuilding::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void ABuilding::OnSelected_Implementation()
{
    UE_LOG(A_LogAshFarm, Log, TEXT("【ABuilding父类提示】:当前Actor被选中:%s"), *GetNameSafe(this));
    HighLightComponent->SetHighlight(true);
}

void ABuilding::OnUnselected_Implementation()
{
    UE_LOG(A_LogAshFarm, Log, TEXT("【ABuilding父类提示】:当前Actor被取消选中:%s"), *GetNameSafe(this));
    HighLightComponent->SetHighlight(false);
}

void ABuilding::OnInteract_Implementation()
{
}

void ABuilding::OnCriticalDurability(float Durability)
{
    FloatingTextComponent->ShowText(TEXT("耐久度即将损坏"), FColor::Red, 2.f);
}

void ABuilding::OnBroken(float Durability)
{
    FloatingTextComponent->ShowText(TEXT("耐久度已损坏"), FColor::Red, 2.f);
}
