// Debug-only: spawns AJellyVFXDebugActor so jelly VFX can be triggered with keys 6-9.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "JellyVFXDebugSubsystem.generated.h"

UCLASS()
class ERASHUJAM_API UJellyVFXDebugSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};
