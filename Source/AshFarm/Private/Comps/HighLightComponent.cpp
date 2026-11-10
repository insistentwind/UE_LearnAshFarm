// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/HighLightComponent.h"
#include "AshFarm.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

// Sets default values for this component's properties
UHighLightComponent::UHighLightComponent() {
  // Set this component to be initialized when the game starts, and to be ticked
  // every frame.  You can turn these features off to improve performance if you
  // don't need them.
  PrimaryComponentTick.bCanEverTick = true;

  // ...
}

// Called when the game starts
void UHighLightComponent::BeginPlay() {
  Super::BeginPlay();

  if (!IsValid(GetOwner())) {
    UE_LOG(A_LogAshFarm, Warning, TEXT("高亮组件: OwnerActor 为空"));
    return;
  }
  OwnerActor = GetOwner();
  // ...
}

// Called every frame
void UHighLightComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction) {
  Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

  // ...
}

void UHighLightComponent::SetHighlight(bool bHighLight) {
  AActor *TargetActor = GetOwner();
  if (!IsValid(TargetActor)) {
    UE_LOG(A_LogAshFarm, Warning, TEXT("高亮组件: OwnerActor 为空"));
    return;
  }

  TArray<UStaticMeshComponent *> MeshComponents;
  TargetActor->GetComponents<UStaticMeshComponent>(MeshComponents);
  if (MeshComponents.Num() == 0) {
    UE_LOG(A_LogAshFarm, Warning,
           TEXT("高亮组件: OwnerActor 没有静态网格组件"));
    return;
  }
  for (const auto &MeshComp : MeshComponents) {
    if (IsValid(MeshComp)) {
      MeshComp->SetRenderCustomDepth(bHighLight);
      MeshComp->SetCustomDepthStencilValue(bHighLight ? 2 : 0);
    }
  }
}
