#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "JellyGameplayVFXSubsystem.generated.h"

class AController;
class UDamageType;
class UNiagaraSystem;

/**
 * Plays the jelly gameplay VFX without touching other systems:
 * - a water trail behind the player while walking (timer, not Tick)
 * - a hit burst when the player takes damage
 * - a hit burst when any other pawn (enemies) takes damage
 * Damage is observed through the engine's AActor::OnTakeAnyDamage delegate,
 * which Apply Damage already broadcasts for both the player and enemies.
 */
UCLASS()
class UJellyGameplayVFXSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> TrailSystem;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> PlayerHitSystem;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> EnemyHitSystem;

	FDelegateHandle ActorSpawnedHandle;
	FTimerHandle TrailTimer;
	FVector LastTrailLocation = FVector::ZeroVector;
	bool bHasLastTrailLocation = false;

	void WatchActor(AActor* Actor);
	void UpdateTrail();

	UFUNCTION()
	void HandleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* InstigatedBy, AActor* DamageCauser);
};
