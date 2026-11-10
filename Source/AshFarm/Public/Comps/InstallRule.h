#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Inventory/InventoryTypes.h"
#include "InstallRule.generated.h"

class AActor;
class UActorComponent;

USTRUCT(BlueprintType, meta = (DisplayName = "组件安装规则"))
struct FInstallRule : public FTableRowBase
{
    GENERATED_BODY()

    FInstallRule() = default;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "组件安装规则", meta = (DisplayName = "组件类"))
    TSubclassOf<UActorComponent> ComponentClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "组件安装规则", meta = (DisplayName = "允许安装的Actor类"))
    TArray<TSubclassOf<AActor>> AllowedActorClasses;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "组件安装规则",
              meta = (DisplayName = "是否允许重复安装同类组件"))
    bool bAllowDuplicate = false; // 是否允许重复安装同类组件

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "组件安装规则", meta = (DisplayName = "安装消耗"))
    TMap<EResourcesType, int32> InstallCosts; // 安装消耗

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "组件安装规则", meta = (DisplayName = "不兼容的升级组件类"))
    TSet<TSubclassOf<UActorComponent>> IncompatibleWith; // 不兼容的升级组件类
};
