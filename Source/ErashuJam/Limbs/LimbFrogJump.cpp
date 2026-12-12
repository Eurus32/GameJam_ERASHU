#include "LimbManagerComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

FVector ULimbManagerComponent::GetKeyboardDirection(const APlayerController& Controller) const
{
    const int32 Forward = Controller.IsInputKeyDown(EKeys::W) - Controller.IsInputKeyDown(EKeys::S);
    const int32 Right = Controller.IsInputKeyDown(EKeys::D) - Controller.IsInputKeyDown(EKeys::A);
    FVector ViewLocation;
    FRotator ViewRotation;
    Controller.GetPlayerViewPoint(ViewLocation, ViewRotation);
    const FRotationMatrix CameraYaw(FRotator(0.f, ViewRotation.Yaw, 0.f));
    return (Forward * CameraYaw.GetUnitAxis(EAxis::X) + Right * CameraYaw.GetUnitAxis(EAxis::Y)).GetSafeNormal();
}

bool ULimbManagerComponent::IsFrogHindLeg(const FLimbData& Data)
{
    // Existing data assets predate the classification field.
    return Data.bFrogHindLeg || Data.Id == TEXT("Frog_RearLeft") || Data.Id == TEXT("Frog_RearRight");
}

void ULimbManagerComponent::UpdateFrogJumpProfile(ACharacter& Character)
{
    int32 HindLegs = 0;
    for (const auto& Pair : AttachedLimbs)
    {
        HindLegs += IsFrogHindLeg(Pair.Value.Data);
    }
    FrogJump = FrogJumpTiers[FMath::Min(HindLegs, 2)];
    auto* Movement = Character.GetCharacterMovement();
    Movement->MaxWalkSpeed = FrogJump.MovementSpeed * CampaignScale + AppliedSpeedBonus;
    Movement->JumpZVelocity = FrogJump.JumpZVelocity * CampaignScale;
    Movement->AirControl = FrogJump.AirControl;
}

void ULimbManagerComponent::StartFrogJump(ACharacter& Character)
{
    const double Time = GetWorld()->GetTimeSeconds();
    if (bUpgradeOpen || Time < FrogNextJumpTime || !FrogJumpDirection.IsNearlyZero()
        || !Character.GetCharacterMovement()->IsMovingOnGround())
    {
        return;
    }
    if (APlayerController* Controller = GetLocalController())
    {
        FrogJumpDirection = GetKeyboardDirection(*Controller);
        Controller->StopMovement();
    }
    if (FrogJumpDirection.IsNearlyZero())
    {
        FrogJumpDirection = Character.GetActorForwardVector().GetSafeNormal2D();
    }
    Character.GetCharacterMovement()->StopMovementImmediately();
    Character.ConsumeMovementInputVector();
    FrogLaunchTime = Time + FrogJump.Windup / FMath::Max(.1f, FrogJump.AnimationRate);
    FrogLandingTime = -1.;
}

void ULimbManagerComponent::UpdateFrogJump(float DeltaTime)
{
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (!Character)
    {
        return;
    }
    auto* Movement = Character->GetCharacterMovement();
    const double Time = GetWorld()->GetTimeSeconds();
    if (bFrogAirborne && Movement->IsMovingOnGround())
    {
        bFrogAirborne = false;
        FrogLandingTime = Time;
        FrogNextJumpTime = Time + FrogJump.Cooldown;
    }
    if (FrogJumpDirection.IsNearlyZero())
    {
        return;
    }
    if (!Movement->IsMovingOnGround() || bUpgradeOpen)
    {
        FrogJumpDirection = FVector::ZeroVector;
        return;
    }
    Character->ConsumeMovementInputVector();
    const FRotator Target = FrogJumpDirection.Rotation();
    const FRotator Rotation = FMath::RInterpConstantTo(Character->GetActorRotation(), Target,
        DeltaTime, Movement->RotationRate.Yaw);
    Character->SetActorRotation(Rotation);
    if (Time < FrogLaunchTime || !Rotation.Equals(Target, 1.f))
    {
        return;
    }
    const float FlightTime = 2.f * Movement->JumpZVelocity / FMath::Max(1.f, -Movement->GetGravityZ());
    const float Forward = FMath::Min(FrogJump.ForwardStrength * CampaignScale,
        FrogJump.MaxJumpDistance * CampaignScale / FMath::Max(.05f, FlightTime));
    Character->LaunchCharacter(FrogJumpDirection * Forward + FVector(0.f, 0.f, Movement->JumpZVelocity), true, true);
    FrogJumpDirection = FVector::ZeroVector;
    bFrogAirborne = true;
}
