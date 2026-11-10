// Fill out your copyright notice in the Description page of Project Settings.
#include "Inventory/FertilityPile.h"
#include "AshFarm.h"
#include "Actors/PlantBed.h"
#include "DrawDebugHelpers.h"

AFertilityPile::AFertilityPile()
{

}

bool AFertilityPile::CanInteractWith_Implementation(const AActor* Target) const
{
    return Target->IsA<APlantBed>();
}

FString AFertilityPile::GetAsSelectedHint_Implementation() const
{
    return TEXT("点击可以添加肥料");
}
void AFertilityPile::OnInteractWith_Implementation(AActor* Target)
{
    if(Target->IsA<APlantBed>())
    {
        APlantBed* PlantBed = Cast<APlantBed>(Target);
        PlantBed->ReceiveFertility(10.f);

        float CurrentFertility = GetResourceAmount(EResourcesType::Fertilizer);
        if(CurrentFertility < 10.f)
        {
            UE_LOG(A_LogAshFarm, Warning, TEXT("肥料不足，无法添加"));
            return;
        }
        AFertilityPile::RemoveFertility(10.f);
        UE_LOG(A_LogAshFarm, Log, TEXT("给种植床ID: %d 添加肥料: %.2f"), PlantBed->BedID, 10.f);
    }
}

