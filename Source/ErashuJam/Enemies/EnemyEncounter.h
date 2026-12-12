#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyEncounter.generated.h"

class ACharacter;
class APlayerController;
class UActorComponent;
class UEnemyHealthLink;
class ULimbManagerComponent;
class UUserWidget;
class UNiagaraSystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEncounterWindup, ACharacter*, Enemy, float, Seconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEncounterEnemyDefeated, AActor*, Enemy, int32, ExperienceAward);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FEncounterProgressChanged, int32, Level, int32, Experience, int32, Required);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEncounterPlayerDefeated);

USTRUCT(BlueprintType)
struct FEncounterEnemyVariant
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy") FName Id;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy", meta=(ClampMin="1")) int32 FirstWave = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy", meta=(ClampMin="0.1")) float HealthScale = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy", meta=(ClampMin="0.1")) float SpeedScale = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy", meta=(ClampMin="0")) float DamageScale = 1.f;
};

UCLASS(Blueprintable)
class ERASHUJAM_API AEnemyEncounter : public AActor
{
    GENERATED_BODY()

public:
    AEnemyEncounter();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter")
    TSoftClassPtr<ACharacter> EnemyClass;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter")
    TSoftClassPtr<UActorComponent> HealthClass;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|VFX")
    TObjectPtr<UNiagaraSystem> EnemyDeathEffect;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|VFX")
    TObjectPtr<UNiagaraSystem> PlayerLevelUpEffect;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Player", meta=(ClampMin="1"))
    float PlayerStartingHealth = 100.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Player")
    bool bShowDefeatScreen = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter")
    TArray<FEncounterEnemyVariant> Variants;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(ClampMin="1"))
    int32 MaxAlive = 24;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(ClampMin="1"))
    int32 StartingAliveTarget = 3;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(ClampMin="1"))
    float WaveSeconds = 25.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(ClampMin="0.15"))
    float SpawnInterval = 1.8f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(ClampMin="1"))
    float SpawnMinDistance = 650.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(ClampMin="1"))
    float SpawnMaxDistance = 1250.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Attack", meta=(ClampMin="1"))
    float MeleeRange = 145.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Attack", meta=(ClampMin="0.1"))
    float WindupSeconds = .40f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Attack", meta=(ClampMin="0.1"))
    float AttackCooldown = 1.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Attack", meta=(ClampMin="0"))
    float EnemyDamage = 10.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Experience", meta=(ClampMin="0"))
    int32 ExperiencePerKill = 10;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Experience", meta=(ClampMin="1"))
    int32 StartingExperienceRequired = 20;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Experience", meta=(ClampMin="0"))
    int32 ExperienceGrowth = 5;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Prototype")
    bool bPrototypeAutoAttack = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Prototype")
    bool bProvidePrototypeLimbManager = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter|Prototype")
    bool bAllowDirectArenaMovement = false;

    UPROPERTY(BlueprintAssignable, Category="Encounter") FEncounterWindup OnEnemyWindup;
    UPROPERTY(BlueprintAssignable, Category="Encounter") FEncounterEnemyDefeated OnEnemyDefeated;
    UPROPERTY(BlueprintAssignable, Category="Encounter") FEncounterProgressChanged OnProgressChanged;
    UPROPERTY(BlueprintAssignable, Category="Encounter") FEncounterPlayerDefeated OnPlayerDefeated;

    UFUNCTION(BlueprintPure, Category="Encounter") int32 GetAliveEnemyCount() const { return Enemies.Num(); }
    UFUNCTION(BlueprintPure, Category="Encounter") int32 GetEncounterLevel() const { return Level; }
    UFUNCTION(BlueprintPure, Category="Encounter") int32 GetExperience() const { return Experience; }
    UFUNCTION(BlueprintPure, Category="Encounter") int32 GetAutoAttackTargetLimit() const;
    UFUNCTION(BlueprintPure, Category="Encounter") bool IsPlayerDefeated() const { return bPlayerDefeated; }
    UFUNCTION(BlueprintPure, Category="Encounter") bool IsDefeatScreenVisible() const;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    friend class FEnemyEncounterTest;
    struct FEnemyState
    {
        double NextMoveAt = 0;
        double NextAttackAt = 0;
        double StrikeAt = 0;
        float DamageScale = 1.f;
    };

    TMap<TWeakObjectPtr<ACharacter>, FEnemyState> Enemies;
    UPROPERTY() TSubclassOf<ACharacter> LoadedEnemyClass;
    UPROPERTY() TSubclassOf<UActorComponent> LoadedHealthClass;
    UPROPERTY() TObjectPtr<UUserWidget> DefeatWidget;
    TWeakObjectPtr<ACharacter> Player;
    TWeakObjectPtr<ULimbManagerComponent> PlayerLimbs;
    FTimerHandle PulseHandle;
    double StartAt = 0;
    double NextSpawnAt = 0;
    double NextPlayerAttackAt = 0;
    int32 Experience = 0;
    int32 Level = 1;
    int32 PendingUpgrades = 0;
    bool bPlayerDefeated = false;

    void Pulse();
    bool ConnectPlayer();
    bool RegisterEnemy(ACharacter* Enemy, const FEncounterEnemyVariant* Variant = nullptr);
    UEnemyHealthLink* ConnectHealth(AActor* Actor, float MissingHealthOverride = 0.f);
    void SpawnEnemy(ACharacter& Target, int32 Wave);
    void UpdateEnemy(ACharacter& Enemy, FEnemyState& State, ACharacter& Target, double Now);
    void AutoAttack(ACharacter& Target, double Now);
    void HandleEnemyDeath(AActor* Enemy, AController* DamageInstigator);
    void HandlePlayerDeath(AActor* Actor, AController* DamageInstigator);
    void ShowDefeatScreen(APlayerController* Controller);
    int32 RequiredExperience() const;
};
