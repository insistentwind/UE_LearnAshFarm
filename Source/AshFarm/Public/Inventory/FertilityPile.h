#pragma once

#include "CoreMinimal.h"
#include "Inventory/Inventory.h"
#include "FertilityPile.generated.h"
/** Please add a class description */
UCLASS(Blueprintable, BlueprintType)
class ASHFARM_API AFertilityPile : public AInventory
{
	GENERATED_BODY()
public:
    // Sets default values for this actor's properties
    AFertilityPile();
    

	virtual bool CanInteractWith_Implementation(const AActor* Target) const override;

	virtual FString GetAsSelectedHint_Implementation() const override;

	void OnInteractWith_Implementation(AActor* Target) override;
};
