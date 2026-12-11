#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EnemyEncounterSubsystem.generated.h"

UCLASS(Config=Game)
class UEnemyEncounterSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& World) override;

private:
    UPROPERTY(Config)
    TArray<FName> AutoStartMaps;
};
