#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "CursorFollowSubsystem.generated.h"

class ACharacter;
class APlayerController;
class UInputComponent;

UCLASS()
class UCursorFollowSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void OnWorldEndPlay(UWorld& World) override;

private:
    void UpdateCursorTarget();
    void ObserveCharacter(ACharacter* Character);

    UFUNCTION()
    void ApplyMovementInput(float DeltaSeconds, FVector OldLocation, FVector OldVelocity);

    FTimerHandle CursorTimer;
    TWeakObjectPtr<UInputComponent> ConfiguredInput;
    TWeakObjectPtr<APlayerController> ObservedController;
    TWeakObjectPtr<ACharacter> ObservedCharacter;
    TOptional<FVector> CursorTarget;
};
