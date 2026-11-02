// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
//#include "Templates/SubclassOf.h"
#include "GameFramework/PlayerController.h"
#include "AshFarmPlayerController.generated.h"

class UNiagaraSystem;
class UInputMappingContext;
class UInputAction;
class UPathFollowingComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  Player controller for a top-down perspective game.
 *  Implements point and click based controls
 */
UCLASS(abstract)
class AAshFarmPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:

	/** Component used for moving along a NavMesh path. */
	UPROPERTY(VisibleDefaultsOnly, Category = AI)
	TObjectPtr<UPathFollowingComponent> PathFollowingComponent;

	/** Time Threshold to know if it was a short press */
	UPROPERTY(EditAnywhere, Category="Input")
	float ShortPressThreshold;

	/** FX Class that we will spawn when clicking */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UNiagaraSystem> FXCursor;

	/** MappingContext */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;
	
	// /** Jump Input Action */
	// UPROPERTY(EditAnywhere, Category="Input")
	// TObjectPtr<UInputAction> SetDestinationClickAction;

	// /** Jump Input Action */
	// UPROPERTY(EditAnywhere, Category="Input")
	// TObjectPtr<UInputAction> SetDestinationTouchAction;

	/** My Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveCameraAction;

		/** 缩放相机*/
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> ZoomCameraAction;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> SelectClickAction;
	/** True if the controlled character should navigate to the mouse cursor. */
	uint32 bMoveToMouseCursor : 1;

	/** Set to true if we're using touch input */
	uint32 bIsTouch : 1;

	// /** Saved location of the character movement destination */
	// FVector CachedDestination;

	/** Time that the click input has been pressed */
	float FollowTime = 0.0f;


public:

	/** Constructor */
	AAshFarmPlayerController();

	// 可以选择所有的Actor
	UPROPERTY(BlueprintReadOnly, Category = "Input")
	TObjectPtr<AActor> SelectedActor;

	UPROPERTY(EditAnywhere, Category = "Input",meta = (ToolTip = "是否显示射线调试"))
	bool bDebugTrace = true;

protected:

	/** Initialize input bindings */
	virtual void SetupInputComponent() override;
	
	// /** Input handlers */
	// void OnInputStarted();
	// void OnSetDestinationTriggered();
	// void OnSetDestinationReleased();
	// void OnTouchTriggered();
	// void OnTouchReleased();

	// /** Helper function to get the move destination */
	// void UpdateCachedDestination();

	// 射线检测
	TObjectPtr<AActor> LineTraceFromMouseCursor();

	void MoveCamera(const FInputActionValue& Value);

	void ZoomCamera(const FInputActionValue& Value);

	void SelectClick(const FInputActionValue& Value);

	// void SelectClickPlantBed(const FInputActionValue& Value);

};


