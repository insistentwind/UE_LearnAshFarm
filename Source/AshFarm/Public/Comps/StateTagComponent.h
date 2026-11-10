// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StateTagComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UStateTagComponent : public UActorComponent {
  GENERATED_BODY()

public:
  // Sets default values for this component's properties
  UStateTagComponent();

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "状态标签",
            meta = (DisplayName = "启用状态标签"))
  TSet<FName> ActiveTags;

  UFUNCTION(BlueprintCallable, Category = "状态标签",
            meta = (DisplayName = "添加状态标签"))
  void AddTag(FName Tag);
  UFUNCTION(BlueprintCallable, Category = "状态标签",
            meta = (DisplayName = "移除状态标签"))
  void RemoveTag(FName Tag);
  UFUNCTION(BlueprintCallable, Category = "状态标签",
            meta = (DisplayName = "检查状态标签"))
  bool HasTag(FName Tag) const;
  UFUNCTION(BlueprintCallable, Category = "状态标签",
            meta = (DisplayName = "清除所有状态标签"))
  void ClearAllTags();
  UFUNCTION(BlueprintCallable, Category = "状态标签",
            meta = (DisplayName = "获取所有状态标签"))
  FString GetAllTagsAsString() const;

  UFUNCTION(BlueprintCallable, Category = "状态标签",
            meta = (DisplayName = "获取启用状态标签数量"))
  int32 GetActiveTagCount() const;

protected:
  // Called when the game starts
  virtual void BeginPlay() override;

public:
  // Called every frame
  virtual void
  TickComponent(float DeltaTime, ELevelTick TickType,
                FActorComponentTickFunction *ThisTickFunction) override;
};
