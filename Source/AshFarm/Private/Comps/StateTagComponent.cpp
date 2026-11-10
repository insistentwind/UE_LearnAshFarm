// Fill out your copyright notice in the Description page of Project Settings.

#include "Comps/StateTagComponent.h"
#include "AshFarm.h"

// Sets default values for this component's properties
UStateTagComponent::UStateTagComponent() {
  // Set this component to be initialized when the game starts, and to be ticked
  // every frame.  You can turn these features off to improve performance if you
  // don't need them.
  PrimaryComponentTick.bCanEverTick = true;

  // ...
}

// Called when the game starts
void UStateTagComponent::BeginPlay() {
  Super::BeginPlay();

  // ...
}

// Called every frame
void UStateTagComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction) {
  Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

  // ...
}

void UStateTagComponent::AddTag(FName Tag) {
  if (Tag == NAME_None) {
    UE_LOG(A_LogAshFarm, Warning, TEXT("StateTagComponent: 添加空标签."));
    return;
  }
  ActiveTags.Add(Tag);
}
void UStateTagComponent::RemoveTag(FName Tag) {
  if (Tag == NAME_None) {
    UE_LOG(A_LogAshFarm, Warning, TEXT("StateTagComponent: 移除空标签."));
    return;
  } else if (!ActiveTags.Contains(Tag)) {
    UE_LOG(A_LogAshFarm, Warning,
           TEXT("StateTagComponent: 尝试移除不存在的标签: %s"),
           *Tag.ToString());
    return;
  }
  ActiveTags.Remove(Tag);
}
bool UStateTagComponent::HasTag(FName Tag) const {
  if (Tag == NAME_None) {
    UE_LOG(A_LogAshFarm, Warning, TEXT("StateTagComponent: 检查空标签."));
    return false;
  }
  return ActiveTags.Contains(Tag);
}
void UStateTagComponent::ClearAllTags() { ActiveTags.Empty(); }
FString UStateTagComponent::GetAllTagsAsString() const {
  FString TagsAsString;
  for (const auto &Tag : ActiveTags) {
    TagsAsString += Tag.ToString() + TEXT("| ");
  }
  return TagsAsString;
}
// ...

int32 UStateTagComponent::GetActiveTagCount() const { return ActiveTags.Num(); }
