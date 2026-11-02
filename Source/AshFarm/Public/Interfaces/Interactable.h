// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

// This class does not need to be modified.
// ① U 前缀类：给 UE 反射系统看的"空壳"
// 它继承 UInterface，本身没有任何函数，只是告诉 UE "这是一个接口"
UINTERFACE(MinimalAPI, Blueprintable)
class UInteractable : public UInterface 
{
	GENERATED_BODY()
};

/**
 * 
 */
class ASHFARM_API IInteractable
{
	GENERATED_BODY()

// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	// 被选中时调用
    // BlueprintNativeEvent 蓝图可覆盖C++的默认代码
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "交互")
    void OnSelected();
    
    // 执行交互
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "交互")
    void OnInteract();

    // BlueprintNativeEvent：C++ 默认实现 + 蓝图可覆盖
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "交互")
    bool IsInteractable() const;
    virtual bool IsInteractable_Implementation() const { return true; }  // ← 内联默认实现
};
