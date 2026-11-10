// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Building/Building.h"
#include "CoreMinimal.h"
#include "FertilizerBin.generated.h"

/**
 *
 */
UCLASS()
class ASHFARM_API AFertilizerBin : public ABuilding {
  GENERATED_BODY()

  virtual void OnSelected_Implementation() override;

  virtual void OnInteract_Implementation() override;
};
