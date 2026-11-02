// Fill out your copyright notice in the Description page of Project Settings.

#include "Actors/PlantBed.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Plants/PlantBase.h"
#include "Kismet/KismetSystemLibrary.h"
#include "DrawDebugHelpers.h"

int32 APlantBed::TotalPlantBeds = 0;    // 初始化静态成员变量
int32 APlantBed::PlantBedIDCounter = 0; // 初始化静态成员变量

// FString GetCropName(ECropType CropType);
// Sets default values
APlantBed::APlantBed() : TransitionCount(0)
{
  // Set this actor to call Tick() every frame.  You can turn this off to
  // improve performance if you don't need it.
  PrimaryActorTick.bCanEverTick = true; // tick开启函数？

  // 降低tick频率
  PrimaryActorTick.TickInterval = 0.4f;

  Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
  Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));

  ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(
      TEXT("/Engine/BasicShapes/Cube.Cube"));

  PlantingPoint = CreateDefaultSubobject<USceneComponent>(TEXT("种植点"));
  PlantMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("植物网格体"));
  PlantMesh->AttachToComponent(PlantingPoint, FAttachmentTransformRules::KeepRelativeTransform);
  PlantMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // 禁用碰撞
  // TEXT是中文转意义宏
  if (MeshAsset.Succeeded())
  {
    Mesh->SetStaticMesh(MeshAsset.Object.Get());
  }
  // 组件绑定
  Mesh->AttachToComponent(Root,
                          FAttachmentTransformRules::KeepRelativeTransform);

  SetRootComponent(Root);

  PlantingPoint->AttachToComponent(Mesh,
                                   FAttachmentTransformRules::KeepRelativeTransform);
  // 种子位置在床上20cm处
  PlantingPoint->SetRelativeLocation(FVector(0.f, 0.f, 20.f));

  // 碰撞设置
  CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("碰撞盒"));

  CollisionBox->AttachToComponent(Mesh,
                                  FAttachmentTransformRules::KeepRelativeTransform);

  // 相对位置
  CollisionBox->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
  // 如何获取到网格体的边界大小呢？
  // 设置碰撞盒大小
  FBoxSphereBounds Bounds = Mesh->GetBounds();
  CollisionBox->SetBoxExtent(Bounds.BoxExtent);

  CollisionBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
  // 模板和类默认对象必须保持固定默认值，避免热重载时更新所有实例的默认属性。
  // 仅为真实种植床分配编号；CDO 的 BedID 保持头文件中的默认值 0。
  if (!IsTemplate())
  {
    BedID = APlantBed::PlantBedIDCounter++;
  }
}
// 定义之后不需要手动调用，UE自动调用？
void APlantBed::OnConstruction(const FTransform &Transform)
{
  Super::OnConstruction(Transform);
  UpdateSoilQuality();
  UpdatePlantMesh();
}

APlantBed::~APlantBed()
{
  // 析构函数
  // 在这里可以释放资源，清理内存等操作
}
// 获取土壤肥力
float APlantBed::GetSoilFertility() const { return SoilFertility; }

// 设置土壤肥力
void APlantBed::SetSoilFertility(float Fertility) { SoilFertility = Fertility; }

// Called when the game starts or when spawned
void APlantBed::BeginPlay()
{
  Super::BeginPlay();
  InitNeighborBeds(); // 初始化邻居种植床
  UpdateSoilQuality();
  // 当游戏开始时，增加种植床的数量
  APlantBed::TotalPlantBeds++;

  if (IsValid(CurrentPlant))
  {
    CurrentPlant->InitializePlantByDataTableRow();
  }

  ensureAlwaysMsgf(MaxSoilFertility > 0.f, TEXT("最大土壤肥沃度必须大于0"));
  ensureAlwaysMsgf(MaxMoisture > 0.f, TEXT("最大湿度必须大于0"));
  // 打印当前种植床的数量
  UE_LOG(A_LogAshFarm, Error, TEXT("当前种植床学号: %d"), BedID);
}

// Called every frame
void APlantBed::Tick(float DeltaTime)
{
  Super::Tick(DeltaTime);

  // UE_LOG(A_LogAshFarm, Warning,
  //        TEXT("Tick, 种植床的数量: %d"
  //             " Tick间隔时间: %f"),
  //        APlantBed::TotalPlantBeds, DeltaTime);

  SoilFertility -= RadiationLevel * PlantBedDefaults::FERTILITY_LOSS_PER_RADIATION * DeltaTime + PlantBedDefaults::FERTILITY_LOSS_PER_AUTO * DeltaTime;
  SoilFertility = FMath::Clamp(SoilFertility, 0.f, MaxSoilFertility); // 限制土壤肥力在0到最大值之间

  // 辐射自愈
  if (RadiationLevel == 0.f)
  {
    SoilFertility += PlantBedDefaults::FERTILITY_RECOVERY_PER_SECOND * DeltaTime;
    SoilFertility = FMath::Clamp(SoilFertility, 0.f, MaxSoilFertility); // 限制土壤肥力在0到最大值之间
    // clamp检测
  }

  // 上面是土壤肥力的变化，下面是土壤湿度的变化
  GetMoistureLoss(); // 设置土壤每秒耗水速度
  Moisture -= PlantBedDefaults::DEFAULT_SOIL_MOISTURE_PER_SECOND * MoistureLossPerSecond * DeltaTime;
  Moisture = FMath::Clamp(Moisture, 0.f, MaxMoisture); // 限制土壤湿度在0到最大值之间

  UpdateSoilQuality();

  // 植物生长
  if (CurrentPlant != nullptr)
  {
    // 构建结构体
    FPlantGrowthContext Context;
    Context.Fertility = SoilFertility;
    Context.Moisture = Moisture;
    Context.Temperature = Temperature;
    Context.RadiationLevel = RadiationLevel;
    Context.Toxicity = Toxicity;
    Context.SoilQuality = SoilQuality;
    Context.SoilType = SoilType;

    if (CurrentPlant->IsDead())
    {
      FVector TextLocation = GetActorLocation() + FVector(0.f, 0.f, 100.f); // 在种植床上方100单位处显示文本
      
      // PrintState();
      // DrawDebugString(GetWorld(),
      //                 TextLocation, // 湿度显示位置
      //                 FString::Printf(TEXT("种植床ID: %d\n 土壤肥力: %f , 土壤状态：%s, 土壤湿度：%.2f, \n植物名称:%s，植物状态：%s, 总生长时间：%s"),
      //                                 BedID, SoilFertility,
      //                                 *GetSoilQualityText(), Moisture, *CurrentPlant->GetPlantName(), *CurrentPlant->GetGrowthStageText(), *CurrentPlant->GetGrowthTimeText()),
      //                 nullptr, FColor::Red,
      //                 DeltaTime); // 由于tick执行很快，所以显示直接0s即可
      return;
    }
    // 执行子类的grow函数
    CurrentPlant->Grow(DeltaTime,
                       Context);
    if (Moisture >= 0.f)
    {
      // 湿度大于0时，植物可以正常生长
      Moisture -= CurrentPlant->GetWaterConsumption() * DeltaTime; // 减少土壤湿度
      Moisture = FMath::Clamp(Moisture, 0.f, MaxMoisture);         // 限制土壤湿度在0到最大值之间
    }
    if (SoilFertility >= 0.f)
    {
      // 肥力大于0时，植物可以正常生长
      SoilFertility -= CurrentPlant->GetFertilityConsumption() * DeltaTime; // 减少土壤肥力
      SoilFertility = FMath::Clamp(SoilFertility, 0.f, MaxSoilFertility);   // 限制土壤肥力在0到最大值之间
    }
    // 更新stress

    // 更新植物网格体
    UpdatePlantMesh();

    // 设置生长阶段
    if (CurrentPlant->SetGrowthStage())
    {
      // 如果生长阶段发生变化，打印日志
      UE_LOG(A_LogAshFarm, Warning, TEXT("种植床ID: %d 当前作物生长阶段: %s"), BedID, *CurrentPlant->GetGrowthStageText());
    }
    const float GrowthProgress = IsValid(CurrentPlant)
                                     ? CurrentPlant->GetGrowthProgress()
                                     : 0.f;
    // PrintState();
  }
}

// End Play event
void APlantBed::EndPlay(const EEndPlayReason::Type EndReason)
{
  Super::EndPlay(EndReason);
  // 在这里可以执行一些清理操作，比如释放资源、保存数据等
  // 可以根据不同的结束原因进行不同的处理
  if (EndReason == EEndPlayReason::Destroyed)
  {
    // Actor被销毁时的处理逻辑
  }
  else if (EndReason == EEndPlayReason::LevelTransition)
  {
    // 场景切换时的处理逻辑
  }
  else if (EndReason == EEndPlayReason::Quit)
  {
    // 游戏退出时的处理逻辑
  }

  APlantBed::TotalPlantBeds--; // 当种植床被销毁时，减少种植床的数量
}
// 静态成员变量需要加上类名，而不是直接调用
int32 APlantBed::GetTotalPlantBeds()
{
  return APlantBed::TotalPlantBeds;
}

void APlantBed::UpdateSoilQuality()
{
  ESoilQuality NewSoilQuality;
  // 土壤肥力预设，根据threshold定义
  if (SoilFertility >= PlantBedDefaults::FERTILITY_FERTILE_THRESHOLD)
  {
    NewSoilQuality = ESoilQuality::Fertile;
  }
  else if (SoilFertility <= PlantBedDefaults::FERTILITY_POOR_THRESHOLD && SoilFertility > FERTILITY_SALINE_THRESHOLD)
  {
    NewSoilQuality = ESoilQuality::Poor;
  }
  else if (SoilFertility <= FERTILITY_SALINE_THRESHOLD)
  {
    NewSoilQuality = ESoilQuality::Saline;
  }
  else
  {
    NewSoilQuality = ESoilQuality::Normal;
  }

  if (NewSoilQuality != SoilQuality)
  {
    TransitionCount++;
    SoilQuality = NewSoilQuality;
    UE_LOG(A_LogAshFarm, Warning, TEXT("种植床ID: %d 土壤肥力: %f 土壤质量: %s 土壤状态转移次数: %d"), BedID, SoilFertility, *GetSoilQualityText(), TransitionCount);
    // 通过UE反射获得META名称
  }
}

float APlantBed::GetGrowthSpeed() const
{
  switch (SoilQuality)
  {
  case ESoilQuality::Fertile:
    return PlantBedDefaults::GROWTH_SPEED_FERTILE;
  case ESoilQuality::Poor:
    return PlantBedDefaults::GROWTH_SPEED_POOR;
  case ESoilQuality::Normal:
    return PlantBedDefaults::GROWTH_SPEED_NORMAL;
  case ESoilQuality::Saline:
    return GROWTH_SPEED_SALINE;
  }

  return 0.f;
}

FString APlantBed::GetSoilQualityText() const
{
  const FText QualityText =
      StaticEnum<ESoilQuality>()->GetDisplayNameTextByValue(
          static_cast<int64>(SoilQuality));

  // 这里期望获得META标识，而不是枚举值的字符串表示
  return QualityText.ToString();
}

void APlantBed::GetMoistureLoss()
{
  switch (SoilQuality)
  {
  case ESoilQuality::Fertile:
    MoistureLossPerSecond = PlantBedDefaults::FERTILITY_MOISTURE_LOSS_MULTI;
    break;

  case ESoilQuality::Normal:
    MoistureLossPerSecond = PlantBedDefaults::NORMAL_MOISTURE_LOSS_MULTI;
    break;

  case ESoilQuality::Poor:
    MoistureLossPerSecond = PlantBedDefaults::POOR_MOISTURE_LOSS_MULTI;
    break;

  case ESoilQuality::Saline:
    MoistureLossPerSecond = PlantBedDefaults::SALINE_MOISTURE_LOSS_MULTI;
    break;

  default:
    MoistureLossPerSecond = 0.f;
  }
}

void APlantBed::UpdatePlantMesh()
{
  if (CurrentPlant != nullptr)
  {
    UStaticMesh *CurrentMesh = CurrentPlant->GetMeshByGrowthProgress();
    if (CurrentMesh != nullptr && PlantMesh->GetStaticMesh() != CurrentMesh)
    {
      PlantMesh->SetStaticMesh(CurrentMesh);
    }
  }
  else
  {
    PlantMesh->SetStaticMesh(nullptr);
  }
}

FString APlantBed::GetSoilTypeText() const
{
  return UEnum::GetValueAsString(SoilType);
}

void APlantBed::ClearDeadPlant()
{
  if (CurrentPlant != nullptr && CurrentPlant->IsDead() && !CurrentPlant->bIsMature)
  {
    CurrentPlant = nullptr;
    UE_LOG(A_LogAshFarm, Warning, TEXT("种植床ID: %d 死亡植物已清除"), BedID);
  }
}

void APlantBed::Harvest()
{
  if (CurrentPlant == nullptr)
  {
    UE_LOG(A_LogAshFarm, Warning, TEXT("种植床ID: %d 没有植物可收获"), BedID);
    return;
  }
  if (CurrentPlant->IsDead())
  {
    UE_LOG(A_LogAshFarm, Warning, TEXT("种植床ID: %d 植物已死亡，无法收获"), BedID);
    return;
  }
  if (!CurrentPlant->bIsMature)
  {
    UE_LOG(A_LogAshFarm, Warning, TEXT("种植床ID: %d 植物未成熟，无法收获,当前生长进度:%f"), BedID, CurrentPlant->GetGrowthProgress());
    return;
  }
  // 直接执行成熟操作，收割植物
  EQuality PlantQuality = CurrentPlant->PlantQuality;
  FString PlantName = CurrentPlant->GetPlantName();
  FString PlantQualityText = CurrentPlant->GetQualityText();
  float HarvestAmount = CurrentPlant->CalculateHarvest();

  // 计算副产品数量
  FString ByproductName = CurrentPlant->PlantConfig.ByproductName;
  float ByproductAmount = 0.f;
  float ByproductChance = CurrentPlant->PlantConfig.ByproductChance;

  if (FMath::FRand() <= ByproductChance)
  {
    HarvestAmount += ByproductAmount;
  }

  UE_LOG(A_LogAshFarm, Warning, TEXT("【收获结果】种植床ID: %d 植物名称: %s, 植物质量: %s \n \
     收获量: %.2f, 副产品: %s 数量: %.2f"),
         BedID, *PlantName, *PlantQualityText, HarvestAmount, *ByproductName, ByproductAmount);
  CurrentPlant = nullptr; // 收获后清空当前植物
  UpdatePlantMesh();      // 更新植物模型
}



void APlantBed::InitNeighborBeds()
{
   // 这里开始寻找邻居Actor
  const FVector MyLocation = GetActorLocation();
  const FVector End = MyLocation + FVector(0.f, 0.f, 10.f);

  const FVector HalfSize(300.f, 300.f, 100.f);

  TArray<AActor *> ActorsToIgnore = {this};

  TArray<FHitResult> HitResults;

  bool bBlockingHits = UKismetSystemLibrary::BoxTraceMulti(
      GetWorld(),  // 世界指针
      MyLocation, // 起点
      End,// 终点
      HalfSize, // 盒子的半尺寸
      GetActorRotation(), 
      UEngineTypes::ConvertToTraceType(ECC_Visibility), // 检测通道
      false,
      ActorsToIgnore, 
      EDrawDebugTrace::ForDuration, 
      HitResults, 
      true,
     FLinearColor::Red,                         // 调试颜色
    FLinearColor::Green,
      3.f                                       // 调试显示 3 秒
      );
  if(!bBlockingHits)
  {
    UE_LOG(A_LogAshFarm, Warning, TEXT("种植床ID: %d 没有检测到邻居种植床"), BedID);
    return;
  }
  for(const auto& HitResult : HitResults)
  {
    APlantBed* OtherBed = Cast<APlantBed>(HitResult.GetActor());
    if (OtherBed && OtherBed != this)
    {
      NeighborBeds.Add(OtherBed);
      UE_LOG(A_LogAshFarm, Warning, TEXT("种植床ID: %d 检测到邻居种植床ID: %d"), BedID, OtherBed->BedID);
    }
  }
}


void APlantBed::PrintState()
{
  FString PrintString = TEXT("");
  FVector TextLocation = GetActorLocation() + FVector(0.f, 0.f, 100.f); // 在种植床上方100单位处显示文本
  if (CurrentPlant != nullptr)
  {
    PrintString = FString::Printf(TEXT("种植床ID: %d\n\n"), BedID);
    PrintString += FString::Printf(TEXT("土壤肥力: %f"), SoilFertility);
    PrintString += FString::Printf(TEXT("土壤状态：%s,"), *GetSoilQualityText());
    PrintString += FString::Printf(TEXT("土壤湿度：%.2f,"), Moisture);
    PrintString += FString::Printf(TEXT("\n\n植物名称:%s,"), *CurrentPlant->GetPlantName());
    PrintString += FString::Printf(TEXT("植物状态：%s,"), *CurrentPlant->GetGrowthStageText());
    PrintString += FString::Printf(TEXT("总生长时间：%s,"), *CurrentPlant->GetGrowthTimeText());
    PrintString += FString::Printf(TEXT("生长进度: %.2f%%"), CurrentPlant->GetGrowthProgress());
    PrintString += FString::Printf(TEXT("逆境:%f, 品质 %s"), RadiationLevel, *CurrentPlant->GetQualityText());
    PrintString += FString::Printf(TEXT("\n\n相邻种植床ID数量:%d, ID:"), NeighborBeds.Num());
    
    for(const auto& NeighborBed : NeighborBeds)
    {
      PrintString += FString::Printf(TEXT(" %d"), NeighborBed->BedID);
    }
    DrawDebugString(GetWorld(),
                    TextLocation, // 湿度显示位置
                    PrintString,
                    nullptr, FColor::Green,
                    1.5f); // 由于tick执行很快，所以显示直接0s即可
  }
}


// ========== 接口实现 ==========
void APlantBed::OnSelected_Implementation()
{
  // 选中时打印状态
  PrintState();
}

void APlantBed::OnInteract_Implementation()
{
  // 交互的时候收获植物
  Harvest();
}


// // 评估种植
// FString APlantBed::EvaluatePlanting(ECropType CropType) const
// {
//   FString Evaluation = FString::Printf(TEXT("【种植评估】 "));
//   if (SoilQuality == ESoilQuality::Saline)
//   {
//     Evaluation += FString::Printf(TEXT("土壤质量为盐碱地，不适合种植作物"));
//     return Evaluation;
//   }
//   else if (Moisture <= PlantBedDefaults::MAX_SOIL_MOISTURE * 0.3f)
//   {
//     Evaluation += FString::Printf(TEXT("土壤湿度低于30%%，请先浇水"));
//     return Evaluation;
//   }
//   else if (RadiationLevel > 0.0f)
//   {
//     Evaluation += FString::Printf(TEXT("辐射等级>0,不适合种植作物"));
//     return Evaluation;
//   }

//   switch (CropType)
//   {
//   case ECropType::Wheat:
//     Evaluation += FString::Printf(TEXT("作物为 %s| 土壤状态:%s（肥力%f）| 水分：%.2f| 结论：何处都可以种植"), *GetCropName(CropType), *GetSoilQualityText(), SoilFertility, Moisture);
//     break;

//   case ECropType::Corn:
//     if (SoilFertility < 50.f || Moisture <= PlantBedDefaults::MAX_SOIL_MOISTURE * 0.5f)
//     {
//       Evaluation += FString::Printf(TEXT("作物为 %s| 土壤状态:%s（肥力%f）| 水分：%.2f| 结论：土壤肥力低于50或湿度低于50%%，作物嫌弃这块地"), *GetCropName(CropType), *GetSoilQualityText(), SoilFertility, Moisture);
//     }
//     else
//     {
//       Evaluation += FString::Printf(TEXT("作物为 %s| 土壤状态:%s（肥力%f）| 水分：%.2f| 结论：可以种植"), *GetCropName(CropType), *GetSoilQualityText(), SoilFertility, Moisture);
//     }
//   }

//   return Evaluation;
// }

// FString GetCropName(ECropType CropType)
// {
//   switch (CropType)
//   {
//   case ECropType::Wheat:
//     return TEXT("小麦");
//   case ECropType::Corn:
//     return TEXT("玉米");
//   default:
//     return TEXT("未知作物");
//   }
// }
