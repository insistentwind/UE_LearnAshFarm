// Copyright Epic Games, Inc. All Rights Reserved.

#include "AshFarmPlayerController.h"
#include "GameFramework/Pawn.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "AshFarmCharacter.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Actors/HandPump.h"
#include "Actors/PlantBed.h"
#include "AshFarm.h"
#include "DrawDebugHelpers.h"
#include "Interfaces/Interactable.h"

AAshFarmPlayerController::AAshFarmPlayerController()
{
    bIsTouch = false;
    bMoveToMouseCursor = false;
    // create the path following comp
    PathFollowingComponent = CreateDefaultSubobject<UPathFollowingComponent>(TEXT("Path Following Component"));
    UpgradeSlotComponent = CreateDefaultSubobject<UUpgradeSlotComponent>(TEXT("升级槽位组件"));

    // configure the controller
    bShowMouseCursor = true;
    DefaultMouseCursor = EMouseCursor::Default;
    // CachedDestination = FVector::ZeroVector;
    FollowTime = 0.f;
}

void AAshFarmPlayerController::SetupInputComponent()
{
    // set up gameplay key bindings
    Super::SetupInputComponent();

    // Only set up input on local player controllers
    if (IsLocalPlayerController())
    {
        // Add Input Mapping Context
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
                ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0);
        }

        // Set up action bindings
        if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
        {
            // Setup mouse input events
            EnhancedInputComponent->BindAction(MoveCameraAction, ETriggerEvent::Triggered, this,
                                               &AAshFarmPlayerController::MoveCamera);
            EnhancedInputComponent->BindAction(ZoomCameraAction, ETriggerEvent::Triggered, this,
                                               &AAshFarmPlayerController::ZoomCamera);
            EnhancedInputComponent->BindAction(SelectClickAction, ETriggerEvent::Triggered, this,
                                               &AAshFarmPlayerController::SelectClick);
            // EnhancedInputComponent->BindAction(SelectClickAction,
            // ETriggerEvent::Completed, this,
            // &AAshFarmPlayerController::SelectClickPlantBed);
            // EnhancedInputComponent->BindAction(SetDestinationClickAction,
            // ETriggerEvent::Started, this,
            // &AAshFarmPlayerController::OnInputStarted);
            // EnhancedInputComponent->BindAction(SetDestinationClickAction,
            // ETriggerEvent::Triggered, this,
            // &AAshFarmPlayerController::OnSetDestinationTriggered);
            // EnhancedInputComponent->BindAction(SetDestinationClickAction,
            // ETriggerEvent::Completed, this,
            // &AAshFarmPlayerController::OnSetDestinationReleased);
            // EnhancedInputComponent->BindAction(SetDestinationClickAction,
            // ETriggerEvent::Canceled, this,
            // &AAshFarmPlayerController::OnSetDestinationReleased);

            // // Setup touch input events
            // EnhancedInputComponent->BindAction(SetDestinationTouchAction,
            // ETriggerEvent::Started, this,
            // &AAshFarmPlayerController::OnInputStarted);
            // EnhancedInputComponent->BindAction(SetDestinationTouchAction,
            // ETriggerEvent::Triggered, this,
            // &AAshFarmPlayerController::OnTouchTriggered);
            // EnhancedInputComponent->BindAction(SetDestinationTouchAction,
            // ETriggerEvent::Completed, this,
            // &AAshFarmPlayerController::OnTouchReleased);
            // EnhancedInputComponent->BindAction(SetDestinationTouchAction,
            // ETriggerEvent::Canceled, this,
            // &AAshFarmPlayerController::OnTouchReleased);
        }
        else
        {
            UE_LOG(LogAshFarm, Error,
                   TEXT("'%s' Failed to find an Enhanced Input Component! This template "
                        "is built to use the Enhanced Input system. If you intend to use "
                        "the legacy system, then you will need to update this C++ file."),
                   *GetNameSafe(this));
        }
    }
}

// void AAshFarmPlayerController::OnInputStarted()
// {
// 	StopMovement();

// 	// Update the move destination to wherever the cursor is pointing at
// 	UpdateCachedDestination();
// }

// void AAshFarmPlayerController::OnSetDestinationTriggered()
// {
// 	// We flag that the input is being pressed
// 	FollowTime += GetWorld()->GetDeltaSeconds();

// 	// Update the move destination to wherever the cursor is pointing at
// 	UpdateCachedDestination();

// 	// Move towards mouse pointer or touch
// 	APawn* ControlledPawn = GetPawn();
// 	if (ControlledPawn != nullptr)
// 	{
// 		FVector WorldDirection = (CachedDestination -
// ControlledPawn->GetActorLocation()).GetSafeNormal();
// 		ControlledPawn->AddMovementInput(WorldDirection, 1.0, false);
// 	}
// }

// void AAshFarmPlayerController::OnSetDestinationReleased()
// {
// 	// If it was a short press
// 	if (FollowTime <= ShortPressThreshold)
// 	{
// 		// We move there and spawn some particles
// 		UAIBlueprintHelperLibrary::SimpleMoveToLocation(this,
// CachedDestination);
// UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FXCursor,
// CachedDestination, FRotator::ZeroRotator, FVector(1.f, 1.f, 1.f), true, true,
// ENCPoolMethod::None, true);
// 	}

// 	FollowTime = 0.f;
// }

// // Triggered every frame when the input is held down
// void AAshFarmPlayerController::OnTouchTriggered()
// {
// 	bIsTouch = true;
// 	OnSetDestinationTriggered();
// }

// void AAshFarmPlayerController::OnTouchReleased()
// {
// 	bIsTouch = false;
// 	OnSetDestinationReleased();
// }

// void AAshFarmPlayerController::UpdateCachedDestination()
// {
// 	// We look for the location in the world where the player has pressed
// the input 	FHitResult Hit; 	bool bHitSuccessful = false; 	if
// (bIsTouch)
// 	{
// 		bHitSuccessful = GetHitResultUnderFinger(ETouchIndex::Touch1,
// ECollisionChannel::ECC_Visibility, true, Hit);
// 	}
// 	else
// 	{
// 		bHitSuccessful =
// GetHitResultUnderCursor(ECollisionChannel::ECC_Visibility, true, Hit);
// 	}

// 	// If we hit a surface, cache the location
// 	if (bHitSuccessful)
// 	{
// 		CachedDestination = Hit.Location;
// 	}
// }

void AAshFarmPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsValid(UpgradeSlotComponent))
    {
        UE_LOG(A_LogAshFarm, Warning, TEXT("【升级槽位组件】: 创建升级槽位组件失败"));
        return;
    }
    // LoadRuleDataTable();
    // LoadFromRuleDataTable();
}

void AAshFarmPlayerController::MoveCamera(const FInputActionValue& Value)
{
    FVector2D InputVector = Value.Get<FVector2D>();

    // get the forward input component vector
    FRotator ForwardRot = GetControlRotation();
    ForwardRot.Pitch = 0.0f;

    // get the right input component vector
    FRotator RightRot = GetControlRotation();
    RightRot.Pitch = 0.0f;
    RightRot.Roll = 0.0f;

    TObjectPtr<APawn> ControlledPawn = GetPawn();

    // add the forward input
    if (ControlledPawn)
    {
        ControlledPawn->AddMovementInput(ForwardRot.RotateVector(FVector::ForwardVector),
                                         InputVector.X + InputVector.Y);

        // add the right input
        ControlledPawn->AddMovementInput(RightRot.RotateVector(FVector::RightVector), InputVector.X - InputVector.Y);
    }
}

void AAshFarmPlayerController::ZoomCamera(const FInputActionValue& Value)
{
    // 缩放是一维的
    float ZoomValue = Value.Get<float>();
    TObjectPtr<AAshFarmCharacter> AshFarmCharacter = Cast<AAshFarmCharacter>(GetPawn());
    if (AshFarmCharacter)
    {
        AshFarmCharacter->ZoomCamera(ZoomValue);
    }
}

void AAshFarmPlayerController::SelectClick(const FInputActionValue& Value)
{
    // 处理点击选择事件
    // 这里可以添加点击选择的逻辑，例如射线检测、UI交互等

    // 如何判断是第一次点击还是第二次点击呢？

    TObjectPtr<AActor> TracedActor = LineTraceFromMouseCursor();
    // 点击空白处或目标已失效时，清空选择，避免对空指针调用 GetName()。
    if (!IsValid(TracedActor.Get()))
    {
        ClearSelection();
        return;
    }
    if (TracedActor == SelectedActor && SelectedActor != nullptr)
    {
        UE_LOG(LogAshFarm, Warning, TEXT("选中了 Actor: %s"), *TracedActor->GetName());
        // 执行效果
        if (TracedActor->Implements<UInteractable>())
        {
            // 选中反馈不受过热、损坏等操作限制影响。
            IInteractable::Execute_OnSelected(TracedActor.Get());
            if (IInteractable::Execute_IsInteractable(TracedActor))
            {
                IInteractable::Execute_OnInteract(TracedActor.Get());
            }
            else
            {
                UE_LOG(LogAshFarm, Warning, TEXT("%s 无法交互"), *TracedActor->GetName());
            }
        }
    }
    else if (IsValid(SelectedActor))
    {
        // 如果点击了一个新的 Actor，而且原来也有选中的Actor, 不用做他那个选择接口
        UE_LOG(LogAshFarm, Warning, TEXT("选中了新的 Actor: %s"), *TracedActor->GetName());

        if (SelectedActor->Implements<UInteractable>() &&
            IInteractable::Execute_CanInteractWith(SelectedActor, TracedActor))
        {
            // 直接执行交互操作
            IInteractable::Execute_OnInteractWith(SelectedActor.Get(), TracedActor.Get());
        }
        else
        {
            UE_LOG(LogAshFarm, Warning, TEXT("%s 无法与 %s 交互"), *SelectedActor->GetName(), *TracedActor->GetName());
            ClearSelection();
            if (TracedActor->Implements<UInteractable>())
            {
                SelectedActor = TracedActor;
                IInteractable::Execute_OnSelected(TracedActor.Get());
            }
        }
    }
    else
    {
        ClearSelection();
        SelectedActor = TracedActor;
        FVector SelectedActorLocation = SelectedActor->GetActorLocation();
        UE_LOG(LogAshFarm, Warning, TEXT("选中了新的 Actor: %s"), *SelectedActor->GetName());
        if (SelectedActor->Implements<UInteractable>())
        {
            IInteractable::Execute_OnSelected(SelectedActor.Get());
            FString SelectedActorHint = IInteractable::Execute_GetAsSelectedHint(SelectedActor);
            if (!SelectedActorHint.IsEmpty())
            {
                DrawDebugString(GetWorld(), SelectedActorLocation, SelectedActorHint, nullptr, FColor::Red, 3.0f);
            }
        }
    }
    return;
}

// void AAshFarmPlayerController::SelectClickPlantBed(const FInputActionValue&
// Value)
// {
// 	TObjectPtr<AActor> TracedActor = LineTraceFromMouseCursor();
// 	// 点击空白处或目标已失效时，清空选择，避免对空指针调用 GetName()。
// 	if (!IsValid(TracedActor.Get()))
// 	{
// 		SelectedActor = nullptr;
// 		return;
// 	}
// 	// 这里可以根据 TracedActor 来判断是否选中了一个 Actor，并进行相应的处理

// 	if(TracedActor->Implements<UInteractable>())
// 	{
// 		IInteractable::Execute_OnSelected(TracedActor.Get());
// 		SelectedActor = TracedActor;
// 	}

// 	return;
// }

TObjectPtr<AActor> AAshFarmPlayerController::LineTraceFromMouseCursor()
{ // 处理点击选择事件
    // 这里可以添加点击选择的逻辑，例如射线检测、UI交互等
    // 把鼠标屏幕坐标转成世界空间的位置和方向
    // Deproject = "反投影"：2D屏幕点 → 3D世界射线
    FVector WorldLocation, WorldDirection;
    // this 对自己进行操作
    if (!this->DeprojectMousePositionToWorld(WorldLocation, WorldDirection))
    {
        return nullptr;
    }

    // 进行射线检测，找到被点击的Actor
    // 射线起点 = 鼠标位置（在摄像机近裁剪面附近）
    // 射线终点 = 沿方向延伸 InteractionDistance
    FVector TraceStart = WorldLocation;
    FVector TraceEnd = TraceStart + WorldDirection * 5000.f; // 5000.f 是射线长度，可以根据需要调整

    // 碰撞查询参数：忽略自己（不然射线永远先打到玩家的碰撞体）
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);

    // 执行射线检测（Visibility通道：可见性，也就是鼠标能点到的）
    FHitResult HitResult;
    bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult,      // 输出：命中结果，包含命中点、命中Actor等
                                                     TraceStart,     // 输入：射线起点
                                                     TraceEnd,       // 输入：射线终点
                                                     ECC_Visibility, // 碰撞通道：Visibility
                                                     QueryParams     // 查询参数
    );

    // 调试用：画一条线，绿色=命中，红色=没命中
    // 参数：世界、起点、终点、颜色、是否持久(false=只画一帧)、持续时间、深度优先级、线宽
    if (bDebugTrace)
    {
        DrawDebugLine(GetWorld(), TraceStart, TraceEnd, bHit ? FColor::Green : FColor::Red, false, 3.0f, 0, 2.0f);
        if (bHit)
        {
            DrawDebugPoint(GetWorld(), HitResult.ImpactPoint, 10.0f, FColor::Yellow, false, 5.0f);
        }
    }

    TObjectPtr<AActor> HitActor = nullptr;
    // 记录命中的Actor（指针赋值！第7章核心）
    // HitResult.GetActor() 返回 AActor*，可能为 nullptr
    if (bHit && IsValid(HitResult.GetActor()))
    {
        HitActor = HitResult.GetActor();
        UE_LOG(LogAshFarm, Log, TEXT("当前选中的 Actor: %s"), *HitActor->GetName());
    }
    else
    {
        HitActor = nullptr;
        UE_LOG(LogAshFarm, Log, TEXT("没有选中任何 Actor"));
    }

    return HitActor;
}

void AAshFarmPlayerController::ClearSelection()
{
    AActor* PreviousActor = SelectedActor.Get();
    SelectedActor = nullptr;
    if (IsValid(PreviousActor) && PreviousActor->Implements<UInteractable>())
    {
        IInteractable::Execute_OnUnselected(PreviousActor);
    }
}

void AAshFarmPlayerController::InstallComponentOnSelected(TSubclassOf<UActorComponent> ComponentClass)
{
    // 动态添加组件
    if (!IsValid(SelectedActor.Get()))
    {
        UE_LOG(LogAshFarm, Warning, TEXT("没有选中任何 Actor，无法安装组件"));
        return;
    }

    if (TObjectPtr<UUpgradeSlotComponent> UpgradeSlot = SelectedActor->FindComponentByClass<UUpgradeSlotComponent>())
    {
        UE_LOG(LogAshFarm, Log, TEXT("选中的 Actor %s 有升级槽位组件，尝试安装组件"), *SelectedActor->GetName());
        UpgradeSlot->InstallUpgrade(ComponentClass);
    }
    else
    {
        UE_LOG(LogAshFarm, Warning, TEXT("选中的 Actor %s 没有升级槽位组件，无法安装组件"), *SelectedActor->GetName());
    }

    // // 检查是否可以安装组件
    // if (!CanInstallByDataTable(ComponentClass, SelectedActor.Get()))
    // {
    //     UE_LOG(LogAshFarm, Warning, TEXT("组件安装失败"));
    //     return;
    // }

    // // 创建组件
    // SelectedActor->AddComponentByClass(ComponentClass, false, FTransform::Identity, false);
    // UE_LOG(LogAshFarm, Warning, TEXT("组件安装成功"));
    // 注册组件
    // 添加组件
}
