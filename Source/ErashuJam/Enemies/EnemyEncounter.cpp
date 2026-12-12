#include "EnemyEncounter.h"

#include "EnemyHealthLink.h"
#include "EnemyDefeatWidget.h"
#include "../Limbs/LimbManagerComponent.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float PulseSeconds = .15f;

bool IsInMelee(const ACharacter& Enemy, const ACharacter& Target, float Range)
{
    return FVector::DistSquared2D(Enemy.GetActorLocation(), Target.GetActorLocation()) <= FMath::Square(Range)
        && FMath::Abs(Enemy.GetActorLocation().Z - Target.GetActorLocation().Z)
            <= Enemy.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + Target.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
}
}

AEnemyEncounter::AEnemyEncounter()
{
    PrimaryActorTick.bCanEverTick = false;
    SetCanBeDamaged(false);
    static ConstructorHelpers::FObjectFinderOptional<UNiagaraSystem> Death(
        TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_Hit.NS_Jelly_Hit"));
    static ConstructorHelpers::FObjectFinderOptional<UNiagaraSystem> LevelUp(
        TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_Upgrade.NS_Jelly_Upgrade"));
    EnemyDeathEffect = Death.Get();
    PlayerLevelUpEffect = LevelUp.Get();
    Variants = {
        { TEXT("Chaser"), 1, 1.f, 1.f, 1.f },
        { TEXT("Runner"), 2, .55f, 1.55f, .75f },
        { TEXT("Bruiser"), 3, 2.2f, .65f, 1.5f }
    };
}

void AEnemyEncounter::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority())
    {
        return;
    }
    LoadedEnemyClass = EnemyClass.LoadSynchronous();
    LoadedHealthClass = HealthClass.LoadSynchronous();
    if (!LoadedEnemyClass || !LoadedHealthClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s requires a valid enemy Character and health component class"), *GetName());
        return;
    }
    StartAt = GetWorld()->GetTimeSeconds();
    GetWorldTimerManager().SetTimer(PulseHandle, this, &ThisClass::Pulse, PulseSeconds, true);
}

void AEnemyEncounter::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(PulseHandle);
    if (IsValid(DefeatWidget))
    {
        DefeatWidget->RemoveFromParent();
        DefeatWidget = nullptr;
    }
    Super::EndPlay(Reason);
}

UEnemyHealthLink* AEnemyEncounter::ConnectHealth(AActor* Actor, float MissingHealthOverride)
{
    if (UEnemyHealthLink* Link = Actor->FindComponentByClass<UEnemyHealthLink>())
    {
        return Link;
    }
    UEnemyHealthLink* Link = NewObject<UEnemyHealthLink>(Actor);
    Link->RegisterComponent();
    if (!Link->Connect(LoadedHealthClass, MissingHealthOverride))
    {
        Link->DestroyComponent();
        return nullptr;
    }
    return Link;
}

bool AEnemyEncounter::ConnectPlayer()
{
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    ACharacter* Target = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
    if (!IsValid(Target))
    {
        return false;
    }
    UEnemyHealthLink* Link = ConnectHealth(Target, PlayerStartingHealth);
    if (!Link)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s could not connect the player's health component"), *GetName());
        GetWorldTimerManager().ClearTimer(PulseHandle);
        return false;
    }
    Link->OnDied.AddUObject(this, &ThisClass::HandlePlayerDeath);
    Player = Target;
    PlayerLimbs = Target->FindComponentByClass<ULimbManagerComponent>();
    if (!PlayerLimbs.IsValid() && bProvidePrototypeLimbManager)
    {
        ULimbManagerComponent* Limbs = NewObject<ULimbManagerComponent>(Target, TEXT("EncounterLimbManager"));
        Target->AddInstanceComponent(Limbs);
        Limbs->RegisterComponent();
        PlayerLimbs = Limbs;
    }

    for (TActorIterator<ACharacter> Actor(GetWorld(), LoadedEnemyClass); Actor; ++Actor)
    {
        RegisterEnemy(*Actor);
    }
    OnProgressChanged.Broadcast(Level, Experience, RequiredExperience());
    return true;
}

bool AEnemyEncounter::RegisterEnemy(ACharacter* Enemy, const FEncounterEnemyVariant* Variant)
{
    if (!IsValid(Enemy))
    {
        return false;
    }
    if (Enemies.Contains(Enemy))
    {
        return true;
    }
    UEnemyHealthLink* Link = ConnectHealth(Enemy);
    if (!Link)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s could not connect %s to the encounter's health component"),
            *GetName(), *Enemy->GetName());
        return false;
    }
    if (Link->IsDead())
    {
        return false;
    }

    // The existing BP drives chase and contact damage through actor-owned timers.
    // This encounter takes over those two actions for its own registered enemies.
    GetWorldTimerManager().ClearAllTimersForObject(Enemy);
    Enemy->GetCapsuleComponent()->SetGenerateOverlapEvents(false);
    Enemy->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    if (!Enemy->GetController())
    {
        Enemy->SpawnDefaultController();
    }
    if (AAIController* AI = Cast<AAIController>(Enemy->GetController()))
    {
        AI->StopMovement();
    }
    Link->OnDied.AddUObject(this, &ThisClass::HandleEnemyDeath);
    FEnemyState& State = Enemies.Add(Enemy);
    if (Variant)
    {
        Link->ScaleStartingHealth(FMath::Max(.1f, Variant->HealthScale));
        Enemy->GetCharacterMovement()->MaxWalkSpeed *= FMath::Max(.1f, Variant->SpeedScale);
        State.DamageScale = FMath::Max(0.f, Variant->DamageScale);
    }
    return true;
}

void AEnemyEncounter::Pulse()
{
    if (bPlayerDefeated || (!Player.IsValid() && !ConnectPlayer()))
    {
        return;
    }

    ACharacter& Target = *Player.Get();
    if (PendingUpgrades > 0 && PlayerLimbs.IsValid() && PlayerLimbs->BeginLimbUpgrade())
    {
        --PendingUpgrades;
        return;
    }

    const double Now = GetWorld()->GetTimeSeconds();
    TArray<TWeakObjectPtr<ACharacter>> ActiveEnemies;
    Enemies.GenerateKeyArray(ActiveEnemies);
    for (const TWeakObjectPtr<ACharacter>& Entry : ActiveEnemies)
    {
        if (ACharacter* Enemy = Entry.Get())
        {
            if (FEnemyState* State = Enemies.Find(Entry))
            {
                UpdateEnemy(*Enemy, *State, Target, Now);
            }
            if (bPlayerDefeated)
            {
                return;
            }
        }
        else
        {
            Enemies.Remove(Entry);
        }
    }

    const int32 Wave = FMath::Max(0, FMath::FloorToInt((Now - StartAt) / FMath::Max(1.f, WaveSeconds)));
    const int32 DesiredAlive = FMath::Min(MaxAlive, StartingAliveTarget + Wave * 2);
    if (Enemies.Num() < DesiredAlive && Now >= NextSpawnAt)
    {
        NextSpawnAt = Now + FMath::Max(.15f, SpawnInterval / (1.f + .15f * Wave));
        SpawnEnemy(Target, Wave + 1);
    }
    if (bPrototypeAutoAttack && Now >= NextPlayerAttackAt)
    {
        AutoAttack(Target, Now);
    }
}

void AEnemyEncounter::SpawnEnemy(ACharacter& Target, int32 Wave)
{
    UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    const ACharacter* Defaults = LoadedEnemyClass->GetDefaultObject<ACharacter>();
    if (!Defaults)
    {
        return;
    }
    const FVector Origin = Target.GetActorLocation() - FVector::UpVector *
        Target.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const float Radius = FMath::Max(SpawnMinDistance, SpawnMaxDistance);
    TArray<const FEncounterEnemyVariant*, TInlineAllocator<4>> Eligible;
    for (const FEncounterEnemyVariant& Variant : Variants)
    {
        if (Wave >= Variant.FirstWave)
        {
            Eligible.Add(&Variant);
        }
    }
    const FEncounterEnemyVariant* Variant = Eligible.IsEmpty() ? nullptr : Eligible[FMath::RandHelper(Eligible.Num())];
    for (int32 Attempt = 0; Attempt < 8; ++Attempt)
    {
        FNavLocation Point;
        const bool bFoundNavPoint = Navigation && Navigation->GetRandomReachablePointInRadius(Origin, Radius, Point)
            && FVector::DistSquared2D(Origin, Point.Location) >= FMath::Square(SpawnMinDistance);
        if (!bFoundNavPoint)
        {
            if (!bAllowDirectArenaMovement)
            {
                continue;
            }
            const float Angle = FMath::FRandRange(0, 2 * UE_PI);
            const FVector Candidate = Origin + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0)
                * FMath::FRandRange(SpawnMinDistance, Radius);
            const FCollisionObjectQueryParams GroundObjects(ECC_WorldStatic);
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByObjectType(Hit, Candidate + FVector(0, 0, 120),
                Candidate - FVector(0, 0, 160), GroundObjects) || Hit.ImpactNormal.Z < .65)
            {
                continue;
            }
            Point.Location = Hit.ImpactPoint;
        }
        const FVector Height(0, 0, Defaults->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f);
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
        if (ACharacter* Enemy = GetWorld()->SpawnActor<ACharacter>(LoadedEnemyClass, Point.Location + Height,
            (Origin - Point.Location).Rotation(), Params))
        {
            if (RegisterEnemy(Enemy, Variant))
            {
                return;
            }
            Enemy->Destroy();
            return;
        }
    }
}

void AEnemyEncounter::UpdateEnemy(ACharacter& Enemy, FEnemyState& State, ACharacter& Target, double Now)
{
    AAIController* AI = Cast<AAIController>(Enemy.GetController());
    if (!AI)
    {
        return;
    }
    const bool bInRange = IsInMelee(Enemy, Target, MeleeRange);
    if (State.StrikeAt > 0 && Now >= State.StrikeAt)
    {
        State.StrikeAt = 0;
        State.NextAttackAt = Now + FMath::Max(.1f, AttackCooldown);
        if (bInRange && AI->LineOfSightTo(&Target))
        {
            UGameplayStatics::ApplyDamage(&Target, EnemyDamage * State.DamageScale, AI, &Enemy, nullptr);
        }
        return;
    }
    if (State.StrikeAt > 0)
    {
        return;
    }
    if (bInRange && AI->LineOfSightTo(&Target))
    {
        AI->StopMovement();
        if (Now >= State.NextAttackAt)
        {
            State.StrikeAt = Now + FMath::Max(.1f, WindupSeconds);
#if ENABLE_DRAW_DEBUG
            if (bPrototypeAutoAttack)
            {
                const FVector Foot = Enemy.GetActorLocation() - FVector::UpVector *
                    (Enemy.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 5.f);
                DrawDebugCircle(GetWorld(), Foot, MeleeRange, 28, FColor::Red, false, WindupSeconds,
                    0, 2.f, FVector::ForwardVector, FVector::RightVector, false);
            }
#endif
            OnEnemyWindup.Broadcast(&Enemy, WindupSeconds);
        }
    }
    else if (Now >= State.NextMoveAt)
    {
        State.NextMoveAt = Now + .5;
        const EPathFollowingRequestResult::Type Request = AI->MoveToActor(&Target, MeleeRange * .7f, false);
        if (Request == EPathFollowingRequestResult::Failed && bAllowDirectArenaMovement)
        {
            AI->MoveToActor(&Target, MeleeRange * .7f, false, false);
        }
    }
}

int32 AEnemyEncounter::GetAutoAttackTargetLimit() const
{
    return PlayerLimbs.IsValid() ? FMath::Max(1, PlayerLimbs->GetFormLevel()) : 1;
}

void AEnemyEncounter::AutoAttack(ACharacter& Target, double Now)
{
    AController* PC = Target.GetController();
    if (!IsValid(PC))
    {
        return;
    }

    struct FAutoAttackCandidate
    {
        TWeakObjectPtr<ACharacter> Enemy;
        double DistanceSquared;
    };

    const FLimbStats Bonus = PlayerLimbs.IsValid() ? PlayerLimbs->GetLimbModifiers() : FLimbStats();
    const double RangeSquared = FMath::Square(FMath::Max(50.f, 420.f + Bonus.AttackRange));
    const FVector Origin = Target.GetActorLocation();
    TArray<FAutoAttackCandidate, TInlineAllocator<24>> Candidates;
    for (const auto& Pair : Enemies)
    {
        if (ACharacter* Enemy = Pair.Key.Get())
        {
            const double Distance = FVector::DistSquared(Enemy->GetActorLocation(), Origin);
            if (Distance <= RangeSquared)
            {
                Candidates.Add({ Enemy, Distance });
            }
        }
    }
    Candidates.Sort([](const FAutoAttackCandidate& A, const FAutoAttackCandidate& B)
    {
        return A.DistanceSquared < B.DistanceSquared;
    });

    int32 TargetsLeft = GetAutoAttackTargetLimit();
    for (const FAutoAttackCandidate& Candidate : Candidates)
    {
        ACharacter* Enemy = Candidate.Enemy.Get();
        if (!Enemy || !Enemies.Contains(Candidate.Enemy) || !PC->LineOfSightTo(Enemy))
        {
            continue;
        }
        NextPlayerAttackAt = Now + 1.f / FMath::Max(.25f, 1.4f + Bonus.AttackSpeed);
#if ENABLE_DRAW_DEBUG
        DrawDebugLine(GetWorld(), Origin, Enemy->GetActorLocation(), FColor::Cyan, false, .18f, 0, 3.f);
#endif
        UGameplayStatics::ApplyDamage(Enemy, FMath::Max(1.f, 30.f + Bonus.Damage), PC, &Target, nullptr);
        if (--TargetsLeft == 0 || !IsValid(PC) || !IsValid(&Target))
        {
            break;
        }
    }
}

void AEnemyEncounter::HandleEnemyDeath(AActor* Enemy, AController* DamageInstigator)
{
    ACharacter* Character = Cast<ACharacter>(Enemy);
    if (!Character || Enemies.Remove(Character) == 0)
    {
        return;
    }
    if (AAIController* AI = Cast<AAIController>(Character->GetController()))
    {
        AI->StopMovement();
    }
    Character->GetCharacterMovement()->DisableMovement();
    Character->SetActorEnableCollision(false);
    Character->SetLifeSpan(.35f);
    if (EnemyDeathEffect && GetNetMode() != NM_DedicatedServer)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, EnemyDeathEffect, Character->GetActorLocation());
    }

    const int32 Award = Player.IsValid() && DamageInstigator && DamageInstigator == Player->GetController()
        ? FMath::Max(0, ExperiencePerKill) : 0;
    const int32 LevelBeforeAward = Level;
    Experience += Award;
    while (Experience >= RequiredExperience())
    {
        Experience -= RequiredExperience();
        ++Level;
        ++PendingUpgrades;
    }
    if (Level > LevelBeforeAward && PlayerLevelUpEffect && Player.IsValid() && GetNetMode() != NM_DedicatedServer)
    {
        const FVector Feet = Player->GetActorLocation() - FVector::UpVector * Player->GetSimpleCollisionHalfHeight();
        if (UNiagaraComponent* Effect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this, PlayerLevelUpEffect, Feet, FRotator::ZeroRotator, FVector(1.f), true, false))
        {
            Effect->SetForceSolo(true);
            Effect->SetTickableWhenPaused(true);
            Effect->Activate(true);
        }
    }
    OnEnemyDefeated.Broadcast(Enemy, Award);
    if (Award > 0)
    {
        OnProgressChanged.Broadcast(Level, Experience, RequiredExperience());
#if ENABLE_DRAW_DEBUG
        if (bPrototypeAutoAttack && GEngine)
        {
            GEngine->AddOnScreenDebugMessage(88713, 3.f, FColor::Green,
                FString::Printf(TEXT("+%d XP  |  Lv.%d  |  %d/%d XP"), Award, Level, Experience, RequiredExperience()));
        }
#endif
    }
}

void AEnemyEncounter::HandlePlayerDeath(AActor* Actor, AController*)
{
    ACharacter* Defeated = Player.Get();
    if (Actor != Defeated || !IsValid(Defeated) || bPlayerDefeated)
    {
        return;
    }
    bPlayerDefeated = true;
    GetWorldTimerManager().ClearTimer(PulseHandle);
    if (ULimbManagerComponent* Limbs = PlayerLimbs.Get())
    {
        Limbs->CancelPlacement();
    }
    Defeated->GetCharacterMovement()->StopMovementImmediately();
    Defeated->GetCharacterMovement()->DisableMovement();
    Defeated->SetActorEnableCollision(false);
    Defeated->SetCanBeDamaged(false);
    APlayerController* PC = Cast<APlayerController>(Defeated->GetController());
    if (PC)
    {
        PC->StopMovement();
        PC->SetIgnoreMoveInput(true);
        PC->SetIgnoreLookInput(true);
    }
    for (const auto& Pair : Enemies)
    {
        const ACharacter* Enemy = Pair.Key.Get();
        if (AAIController* AI = Enemy ? Cast<AAIController>(Enemy->GetController()) : nullptr)
        {
            AI->StopMovement();
        }
    }
    if (bShowDefeatScreen && PC && PC->IsLocalController())
    {
        ShowDefeatScreen(PC);
    }
    OnPlayerDefeated.Broadcast();
}

void AEnemyEncounter::ShowDefeatScreen(APlayerController* Controller)
{
    UEnemyDefeatWidget* Screen = CreateWidget<UEnemyDefeatWidget>(Controller);
    if (Screen && Screen->AddToPlayerScreen(100))
    {
        DefeatWidget = Screen;
        Screen->ActivateDefeatInput();
    }
}

bool AEnemyEncounter::IsDefeatScreenVisible() const
{
    return IsValid(DefeatWidget) && DefeatWidget->IsInViewport();
}

int32 AEnemyEncounter::RequiredExperience() const
{
    return FMath::Max(1, StartingExperienceRequired + (Level - 1) * ExperienceGrowth);
}
