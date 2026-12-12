#include "JellyGameplayVFXSubsystem.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

namespace JellyGameplayVFX
{
	const TCHAR* TrailPath = TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_Trail.NS_Jelly_Trail");
	const TCHAR* PlayerHitPath = TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_PlayerHit.NS_Jelly_PlayerHit");
	const TCHAR* EnemyHitPath = TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_EnemyHit.NS_Jelly_EnemyHit");

	// How often the trail checks the player's movement, and the spacing between trail puddles.
	constexpr float TrailInterval = 0.1f;
	constexpr float TrailSpacing = 130.f;
	constexpr float TrailMinSpeed = 100.f;
}

bool UJellyGameplayVFXSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UJellyGameplayVFXSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	TrailSystem = LoadObject<UNiagaraSystem>(nullptr, JellyGameplayVFX::TrailPath);
	PlayerHitSystem = LoadObject<UNiagaraSystem>(nullptr, JellyGameplayVFX::PlayerHitPath);
	EnemyHitSystem = LoadObject<UNiagaraSystem>(nullptr, JellyGameplayVFX::EnemyHitPath);

	// Pawns already in the level, then every pawn spawned later (enemy waves, respawns).
	for (TActorIterator<APawn> It(&InWorld); It; ++It)
	{
		WatchActor(*It);
	}
	ActorSpawnedHandle = InWorld.AddOnActorSpawnedHandler(
		FOnActorSpawned::FDelegate::CreateUObject(this, &ThisClass::WatchActor));

	if (TrailSystem)
	{
		InWorld.GetTimerManager().SetTimer(TrailTimer, this, &ThisClass::UpdateTrail,
			JellyGameplayVFX::TrailInterval, true);
	}
}

void UJellyGameplayVFXSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
		World->GetTimerManager().ClearTimer(TrailTimer);
	}
	Super::Deinitialize();
}

void UJellyGameplayVFXSubsystem::WatchActor(AActor* Actor)
{
	if (IsValid(Actor) && Actor->IsA<APawn>())
	{
		Actor->OnTakeAnyDamage.AddUniqueDynamic(this, &ThisClass::HandleDamage);
	}
}

void UJellyGameplayVFXSubsystem::HandleDamage(AActor* DamagedActor, float Damage, const UDamageType*,
	AController*, AActor*)
{
	if (!IsValid(DamagedActor) || !FMath::IsFinite(Damage) || Damage <= 0.f)
	{
		return;
	}

	const APawn* Pawn = Cast<APawn>(DamagedActor);
	UNiagaraSystem* System = Pawn && Pawn->IsPlayerControlled() ? PlayerHitSystem.Get() : EnemyHitSystem.Get();
	if (System)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, System, DamagedActor->GetActorLocation(),
			FRotator::ZeroRotator, FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
	}
}

void UJellyGameplayVFXSubsystem::UpdateTrail()
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const ACharacter* Character = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || !Movement->IsMovingOnGround()
		|| Character->GetVelocity().Size2D() < JellyGameplayVFX::TrailMinSpeed)
	{
		bHasLastTrailLocation = false;
		return;
	}

	FVector Feet = Character->GetActorLocation();
	Feet.Z -= Character->GetSimpleCollisionHalfHeight() - 2.f;
	if (bHasLastTrailLocation && FVector::Dist2D(Feet, LastTrailLocation) < JellyGameplayVFX::TrailSpacing)
	{
		return;
	}

	LastTrailLocation = Feet;
	bHasLastTrailLocation = true;
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, TrailSystem, Feet,
		FRotator(0.f, Character->GetActorRotation().Yaw, 0.f), FVector::OneVector,
		true, true, ENCPoolMethod::AutoRelease);
}
