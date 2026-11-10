// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/AutoFertilityComponent.h"
#include "Actors/PlantBed.h"

// Sets default values for this component's properties
UAutoFertilityComponent::UAutoFertilityComponent() {
  // Set this component to be initialized when the game starts, and to be ticked
  // every frame.  You can turn these features off to improve performance if you
  // don't need them.
  PrimaryComponentTick.bCanEverTick = true;

  // ...
}

// Called when the game starts
void UAutoFertilityComponent::BeginPlay() {
  Super::BeginPlay();

  OwnerActor = Cast<APlantBed>(GetOwner());
  if (!IsValid(OwnerActor)) {
    UE_LOG(LogTemp, Error,
           TEXT("AutoFertilityComponent: Owner is not a PlantBed"));
    return;
  }
  // ...
}

// Called every frame
void UAutoFertilityComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction) {
  Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

  float CurrentFertility = OwnerActor->GetSoilFertility();

  if (CurrentFertility <= FertilityThreshold) {
    // 开始添加肥料
    if (InternalStorage > 0.f) {
      float FertilityToAdd =
          FMath::Min(FertilityAmountPerTick, InternalStorage);
      OwnerActor->SetSoilFertility(CurrentFertility + FertilityToAdd);
      InternalStorage -= FertilityToAdd;
    } else {
      UE_LOG(A_LogAshFarm, Warning,
             TEXT("AutoFertilityComponent: 内部存储的肥料量不足"));
    }
  }
  // ...
}

void UAutoFertilityComponent::Refill(float Amount) {
  InternalStorage += Amount;
  InternalStorage = FMath::Clamp(InternalStorage, 0.f, MaxInternalStorage);
}
