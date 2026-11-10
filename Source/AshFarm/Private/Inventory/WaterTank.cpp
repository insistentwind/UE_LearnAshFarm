// Fill out your copyright notice in the Description page of Project Settings.
#include "Inventory/WaterTank.h"
#include "AshFarm.h"
#include "Actors/PlantBed.h"
#include "DrawDebugHelpers.h"

AWaterTank::AWaterTank()
{

}

bool AWaterTank::CanInteractWith_Implementation(const AActor* Target) const
{
    if(Target == nullptr)
    {
        return false;
    }
    else if(Target->IsA(APlantBed::StaticClass()))
    {
        return true;
    }
    return false;
}
FString AWaterTank::GetAsSelectedHint_Implementation() const
{
    // 选中时打印水箱信息
    FString Info = TEXT("点击浇水");
    return Info;
}

void AWaterTank::OnInteractWith_Implementation(AActor* Target)
{
    if(Target == nullptr)
    {
        return;
    }
    else if(Target->IsA(APlantBed::StaticClass()))
    {
        APlantBed* PlantBed = Cast<APlantBed>(Target);
        if(PlantBed != nullptr)
        {
            // 这里可以调用 PlantBed 的方法来浇水
            // 例如：PlantBed->WaterPlants();
            
            // 设 每次浇水浇10单位水分
            float CurrentWater = GetResourceAmount(EResourcesType::Water);
            if(CurrentWater < 10.f)
            {
                UE_LOG(A_LogAshFarm, Warning, TEXT("水箱水位不足，无法浇水"));
                return;
            }
            PlantBed->ReceiveMoisture(10.f);
            AWaterTank::RemoveWater(10.f);

            UE_LOG(A_LogAshFarm, Log, TEXT("浇水给种植床ID: %d, 浇水量: %.2f"), PlantBed->BedID, 10.f);
        }
    }
}


