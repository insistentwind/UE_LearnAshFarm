// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FloatingTextComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ASHFARM_API UFloatingTextComponent : public UActorComponent {
  GENERATED_BODY()

public:
  // Sets default values for this component's properties
  UFloatingTextComponent();

protected:
  // Called when the game starts
  virtual void BeginPlay() override;

  TObjectPtr<AActor> OwnerActor; // 拥有者Actor指针

public:
  // Called every frame
  virtual void
  TickComponent(float DeltaTime, ELevelTick TickType,
                FActorComponentTickFunction *ThisTickFunction) override;

  UFUNCTION(BlueprintCallable, Category = "浮点文本",
            meta = (DisplayName = "显示文本"))
  void ShowText(const FString &Text, const FColor &Color = FColor::White,
                float Duration = 2.0f);
};
