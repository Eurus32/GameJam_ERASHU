#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LimbTypes.h"
#include "LimbSlotComponent.generated.h"

class ULimbManagerComponent;

UCLASS(ClassGroup=(Limb), meta=(BlueprintSpawnableComponent))
class ERASHUJAM_API ULimbSlotComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb") FName SlotId;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb") ELimbSlotType SlotType = ELimbSlotType::Universal;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Limb") TMap<FName, FTransform> LimbAlignmentById;

    UFUNCTION(BlueprintPure, Category="Limb") FName GetRuntimeId() const { return RuntimeId; }

protected:
    virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
    friend class ULimbManagerComponent;
    TWeakObjectPtr<ULimbManagerComponent> Manager;
    FName RuntimeId;
};
