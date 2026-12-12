#include "JellyVFXDebugActor.h"

#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

namespace JellyVFXDebug
{
	static const TCHAR* SplatPath = TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_Splat.NS_Jelly_Splat");
	static const TCHAR* AttackPath = TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_Attack.NS_Jelly_Attack");
	static const TCHAR* HitPath = TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_Hit.NS_Jelly_Hit");
	static const TCHAR* UpgradePath = TEXT("/Game/Developers/Selim/VFX/Niagara/NS_Jelly_Upgrade.NS_Jelly_Upgrade");
}

AJellyVFXDebugActor::AJellyVFXDebugActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetCanBeDamaged(false);
}

void AJellyVFXDebugActor::BeginPlay()
{
	Super::BeginPlay();

	SplatSystem = LoadObject<UNiagaraSystem>(nullptr, JellyVFXDebug::SplatPath);
	AttackSystem = LoadObject<UNiagaraSystem>(nullptr, JellyVFXDebug::AttackPath);
	HitSystem = LoadObject<UNiagaraSystem>(nullptr, JellyVFXDebug::HitPath);
	UpgradeSystem = LoadObject<UNiagaraSystem>(nullptr, JellyVFXDebug::UpgradePath);

	TryBindInput();
}

void AJellyVFXDebugActor::TryBindInput()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		// The player controller may not exist yet on the first frame; try again shortly.
		GetWorldTimerManager().SetTimer(BindRetryHandle, this, &AJellyVFXDebugActor::TryBindInput, 0.25f, false);
		return;
	}

	EnableInput(PC);
	if (!InputComponent)
	{
		return;
	}

	InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &AJellyVFXDebugActor::PlaySplat);
	InputComponent->BindKey(EKeys::Seven, IE_Pressed, this, &AJellyVFXDebugActor::PlayAttack);
	InputComponent->BindKey(EKeys::Eight, IE_Pressed, this, &AJellyVFXDebugActor::PlayHit);
	InputComponent->BindKey(EKeys::Nine, IE_Pressed, this, &AJellyVFXDebugActor::PlayUpgrade);

	// Do not swallow the number keys in case gameplay also uses them.
	InputComponent->bBlockInput = false;
	for (FInputKeyBinding& Binding : InputComponent->KeyBindings)
	{
		Binding.bConsumeInput = false;
	}

	UE_LOG(LogTemp, Log, TEXT("JellyVFXDebug: keys 6-9 bound (Splat / Attack / Hit / Upgrade)."));
}

void AJellyVFXDebugActor::PlaySplat()
{
	SpawnOnPawn(SplatSystem, /*bAtFeet*/ true, /*bUsePawnRotation*/ false, TEXT("6: Splat"));
}

void AJellyVFXDebugActor::PlayAttack()
{
	SpawnOnPawn(AttackSystem, /*bAtFeet*/ false, /*bUsePawnRotation*/ true, TEXT("7: Attack"));
}

void AJellyVFXDebugActor::PlayHit()
{
	SpawnOnPawn(HitSystem, /*bAtFeet*/ false, /*bUsePawnRotation*/ false, TEXT("8: Hit"));
}

void AJellyVFXDebugActor::PlayUpgrade()
{
	SpawnOnPawn(UpgradeSystem, /*bAtFeet*/ true, /*bUsePawnRotation*/ false, TEXT("9: Upgrade"));
}

void AJellyVFXDebugActor::SpawnOnPawn(UNiagaraSystem* System, bool bAtFeet, bool bUsePawnRotation, const TCHAR* DebugName) const
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;

	if (!System || !Pawn)
	{
		UE_LOG(LogTemp, Warning, TEXT("JellyVFXDebug: %s skipped (system loaded: %d, pawn: %d)."), DebugName, System != nullptr, Pawn != nullptr);
		return;
	}

	FVector Location = Pawn->GetActorLocation();
	if (bAtFeet)
	{
		Location.Z -= Pawn->GetSimpleCollisionHalfHeight();
	}

	const FRotator Rotation = bUsePawnRotation ? FRotator(0.f, Pawn->GetActorRotation().Yaw, 0.f) : FRotator::ZeroRotator;

	UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, System, Location, Rotation);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Cyan, FString::Printf(TEXT("Jelly VFX %s"), DebugName));
	}
}
