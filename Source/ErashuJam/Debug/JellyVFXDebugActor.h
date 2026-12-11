// Debug-only helper: plays the jelly VFX on the player pawn with number keys 1-4.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "JellyVFXDebugActor.generated.h"

class UNiagaraSystem;

/**
 * Spawned automatically by UJellyVFXDebugSubsystem in Game/PIE worlds (never in Shipping).
 *   1 = NS_Jelly_Splat   (at feet)
 *   2 = NS_Jelly_Attack  (at center, facing pawn forward)
 *   3 = NS_Jelly_Hit     (at center)
 *   4 = NS_Jelly_Upgrade (at feet)
 */
UCLASS(NotPlaceable, Transient)
class ERASHUJAM_API AJellyVFXDebugActor : public AActor
{
	GENERATED_BODY()

public:
	AJellyVFXDebugActor();

protected:
	virtual void BeginPlay() override;

private:
	void TryBindInput();

	void PlaySplat();
	void PlayAttack();
	void PlayHit();
	void PlayUpgrade();

	void SpawnOnPawn(UNiagaraSystem* System, bool bAtFeet, bool bUsePawnRotation, const TCHAR* DebugName) const;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> SplatSystem;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> AttackSystem;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> HitSystem;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> UpgradeSystem;

	FTimerHandle BindRetryHandle;
};
