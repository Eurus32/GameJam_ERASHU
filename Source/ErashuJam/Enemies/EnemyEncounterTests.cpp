#if WITH_DEV_AUTOMATION_TESTS

#include "EnemyEncounter.h"
#include "EnemyHealthLink.h"
#include "../Limbs/LimbManagerComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyEncounterTest, "ErashuJam.Enemies.BeyzaEncounter",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FEnemyEncounterTest::RunTest(const FString& Parameters)
{
    UWorld* World = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType == EWorldType::Game)
        {
            World = Context.World();
            break;
        }
    }
    if (!TestNotNull(TEXT("Game world"), World))
    {
        return false;
    }
    TActorIterator<AEnemyEncounter> Encounters(World);
    if (!TestTrue(TEXT("Beyza map activates its enemy encounter"), bool(Encounters)))
    {
        return false;
    }
    AEnemyEncounter* Encounter = *Encounters;
    Encounter->bPrototypeAutoAttack = false;
    APlayerController* PC = World->GetFirstPlayerController();
    APawn* Pawn = PC ? PC->GetPawn() : nullptr;
    if (!TestNotNull(TEXT("Possessed test character"), Pawn))
    {
        return false;
    }
    ULimbManagerComponent* Limbs = Pawn->FindComponentByClass<ULimbManagerComponent>();
    if (!TestNotNull(TEXT("XP can access limb upgrades"), Limbs))
    {
        return false;
    }
    Limbs->CancelPlacement();

    ACharacter* Enemy = nullptr;
    for (TActorIterator<ACharacter> Actor(World); Actor; ++Actor)
    {
        if (!Actor->IsPlayerControlled())
        {
            const UEnemyHealthLink* Health = Actor->FindComponentByClass<UEnemyHealthLink>();
            if (Health && !Health->IsDead())
            {
                Enemy = *Actor;
                break;
            }
        }
    }
    if (!TestNotNull(TEXT("Encounter has a living, registered enemy"), Enemy))
    {
        return false;
    }
    TestNotNull(TEXT("The enemy has an AI controller"), Enemy->GetController());
    TestTrue(TEXT("Living enemy limit is respected"), Encounter->GetAliveEnemyCount() <= Encounter->MaxAlive);
    const int32 CountBefore = Encounter->GetAliveEnemyCount();
    const int32 LevelBefore = Encounter->GetEncounterLevel();
    const int32 ExperienceBefore = Encounter->GetExperience();
    Encounter->ExperiencePerKill = Encounter->StartingExperienceRequired
        + (LevelBefore - 1) * Encounter->ExperienceGrowth - ExperienceBefore;

    UGameplayStatics::ApplyDamage(Enemy, 100000.f, PC, Pawn, nullptr);
    TestTrue(TEXT("Existing health component reports death"), Enemy->FindComponentByClass<UEnemyHealthLink>()->IsDead());
    TestFalse(TEXT("Defeated enemy no longer blocks movement"), Enemy->GetActorEnableCollision());
    TestEqual(TEXT("Defeated enemy frees one encounter slot"), Encounter->GetAliveEnemyCount(), CountBefore - 1);
    TestEqual(TEXT("A player kill reaching the XP threshold grants one level"),
        Encounter->GetEncounterLevel(), LevelBefore + 1);
    const int32 LevelAfter = Encounter->GetEncounterLevel();
    const int32 ExperienceAfter = Encounter->GetExperience();
    UGameplayStatics::ApplyDamage(Enemy, 100000.f, PC, Pawn, nullptr);
    TestEqual(TEXT("A dead enemy cannot award XP twice"), Encounter->GetExperience(), ExperienceAfter);
    TestEqual(TEXT("A dead enemy cannot grant a duplicate level"), Encounter->GetEncounterLevel(), LevelAfter);
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.4f));
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, LimbManager = TWeakObjectPtr<ULimbManagerComponent>(Limbs)]
    {
        if (ULimbManagerComponent* Manager = LimbManager.Get())
        {
            TestEqual(TEXT("The earned level opens the three-card limb screen"), Manager->GetCurrentOptions().Num(), 3);
            Manager->CancelPlacement();
        }
        return true;
    }));
    return true;
}

#endif
