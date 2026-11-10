#pragma once

#include "CoreMinimal.h"
#include "Inventory/Inventory.h"
#include "WaterTank.generated.h"


/** Please add a class description */
UCLASS(Blueprintable, BlueprintType)
class ASHFARM_API AWaterTank : public AInventory
{
	GENERATED_BODY()
public:
    // Sets default values for this actor's properties
    AWaterTank();

    virtual bool CanInteractWith_Implementation(const AActor* Target) const override;

    virtual FString GetAsSelectedHint_Implementation() const override;

    void OnInteractWith_Implementation(AActor* Target) override;

};
