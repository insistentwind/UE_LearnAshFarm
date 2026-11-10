// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/GreenhouseComponent.h"
#include "Engine/StaticMesh.h"

// Sets default values for this component's properties
UGreenhouseComponent::UGreenhouseComponent() {
  // Set this component to be initialized when the game starts, and to be ticked
  // every frame.  You can turn these features off to improve performance if you
  // don't need them.
  PrimaryComponentTick.bCanEverTick = true;

  Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("玻璃帐篷"));
  Mesh->AttachToComponent(this,
                          FAttachmentTransformRules::KeepRelativeTransform);
  ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(
      TEXT("/Game/PolygonFarm/Meshes/Buildings/"
           "SM_Bld_Greenhouse_01.SM_Bld_Greenhouse_01"));
  if (!MeshAsset.Succeeded()) {
    UE_LOG(LogTemp, Error, TEXT("绿色大棚组件: 加载网格资产失败"));
    MeshAsset = ConstructorHelpers::FObjectFinder<UStaticMesh>(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
  }
  Mesh->SetStaticMesh(MeshAsset.Object);
  // ...

  Mesh->SetRelativeScale3D(FVector(0.5f));
}

// Called when the game starts
void UGreenhouseComponent::BeginPlay() {
  Super::BeginPlay();

  // ...

  FVector Origin, BoxExtent;
  GetOwner()->GetActorBounds(false, Origin, BoxExtent);

  // 知道自己的mesh大小
  FVector MeshOrigin;
  FVector MeshBoxExtent;
  Mesh->GetLocalBounds(MeshOrigin, MeshBoxExtent);

  FVector Scale = BoxExtent / MeshBoxExtent;
  Mesh->SetRelativeScale3D(Scale);
}

// Called every frame
void UGreenhouseComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction) {
  Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

  // ...
}
