#include "LimbManagerComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LimbSlotComponent.h"

bool ULimbManagerComponent::IsBodyComplete() const
{
    const TArray<ULimbSlotComponent*> BodySlots = GetSlots();
    return !BodySlots.IsEmpty() && !BodySlots.ContainsByPredicate([this](const ULimbSlotComponent* Slot)
    {
        return !IsSlotOccupied(Slot->GetRuntimeId());
    });
}

void ULimbManagerComponent::CheckFormEvolution()
{
    if (FormLevel != 1 || AttachedLimbs.Num() < 5 || !IsBodyComplete())
    {
        return;
    }

    FormLevel = 2;
    if (UStaticMeshComponent* Torso = Cast<UStaticMeshComponent>(PrototypeTorso); Torso && IsValid(EvolvedTorsoMesh))
    {
        Torso->SetStaticMesh(EvolvedTorsoMesh);
    }
    OnFormEvolved.Broadcast(FormLevel);
}

int32 ULimbManagerComponent::CountMountedType(ELimbType Type) const
{
    int32 Count = 0;
    for (const auto& Pair : AttachedLimbs)
    {
        Count += Pair.Value.Data.Type == Type;
    }
    return Count;
}

ELimbFusion ULimbManagerComponent::GetAvailableFusion() const
{
    const auto CanFuse = [this](ELimbType Source, int32 Required, const FLimbData& Result, ELimbType ResultType)
    {
        if (Result.Type != ResultType || CountMountedType(Source) < Required)
        {
            return false;
        }
        for (const auto& Pair : AttachedLimbs)
        {
            if (Pair.Value.Data.Type == Source && IsCompatible(Result, Pair.Key))
            {
                return true;
            }
        }
        return false;
    };

    if (CanFuse(ELimbType::Wing, 2, DragonWingResult, ELimbType::DragonWing))
    {
        return ELimbFusion::DragonWing;
    }
    // The equipped wing occupies the fifth slot. The current arm reward can
    // supply the fifth ingredient without replacing that wing first.
    const bool bIncludesArmReward = CountMountedType(ELimbType::Wing) == 1 && IsBodyComplete()
        && Options.ContainsByPredicate([](const FLimbData& Data) { return Data.Type == ELimbType::Arm; });
    return CanFuse(ELimbType::Arm, bIncludesArmReward ? 4 : 5, WingResult, ELimbType::Wing)
        ? ELimbFusion::Wing : ELimbFusion::None;
}

bool ULimbManagerComponent::ConfirmFusion()
{
    const ELimbFusion Fusion = GetAvailableFusion();
    if (!bUpgradeOpen || SelectedOption != INDEX_NONE || Fusion == ELimbFusion::None)
    {
        return false;
    }

    const bool bDragon = Fusion == ELimbFusion::DragonWing;
    const ELimbType SourceType = bDragon ? ELimbType::Wing : ELimbType::Arm;
    const FLimbData& Result = bDragon ? DragonWingResult : WingResult;
    const int32 Required = bDragon ? 2 : FMath::Min(5, CountMountedType(ELimbType::Arm));
    TArray<FName> Sources;
    FName Destination;
    for (const ULimbSlotComponent* Slot : GetSlots())
    {
        const FName Id = Slot->GetRuntimeId();
        const FAttachedLimb* Existing = AttachedLimbs.Find(Id);
        if (Existing && Existing->Data.Type == SourceType)
        {
            Sources.Add(Id);
            if (Destination.IsNone() && IsCompatible(Result, Id))
            {
                Destination = Id;
            }
        }
    }

    if (Sources.Num() < Required || Destination.IsNone())
    {
        return false;
    }
    Sources.RemoveSingle(Destination);
    Sources.SetNum(Required - 1);
    Sources.Add(Destination);
    UMeshComponent* Visual = CreateVisual(Result, Slots.FindChecked(Destination), false);
    if (!IsValid(Visual))
    {
        return false;
    }
    if (Cast<USkeletalMeshComponent>(Visual))
    {
        Visual->SetComponentTickEnabled(true);
    }
    for (FName Source : Sources)
    {
        DestroyMountedLimb(Source);
    }
    FAttachedLimb& Limb = AttachedLimbs.Add(Destination);
    Limb.Data = Result;
    Limb.Mesh = Visual;
    FinishUpgrade(true, Result.Id);
    return true;
}

bool ULimbManagerComponent::ActivateWingAbility()
{
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
    UWorld* World = GetWorld();
    if (!World || !Movement || bUpgradeOpen || World->IsPaused() || !Movement->IsMovingOnGround()
        || World->GetTimeSeconds() < WingAbilityReadyAt)
    {
        return false;
    }

    const bool bDragon = CountMountedType(ELimbType::DragonWing) > 0;
    const int32 Wings = CountMountedType(ELimbType::Wing);
    if (!bDragon && Wings == 0)
    {
        return false;
    }

    FVector Direction = Movement->Velocity.GetSafeNormal2D();
    if (Direction.IsNearlyZero())
    {
        Direction = Character->GetActorForwardVector().GetSafeNormal2D();
    }
    const FVector2D Launch = bDragon ? DragonWingLaunch : Wings >= 2 ? WingLaunch : GlideLaunch;
    Character->LaunchCharacter(Direction * Launch.X + FVector::UpVector * Launch.Y, true, true);
    WingAbilityReadyAt = World->GetTimeSeconds() + FMath::Max(0.f, WingCooldown);
    return true;
}

void ULimbManagerComponent::TriggerWingAbility()
{
    ActivateWingAbility();
}
