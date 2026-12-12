#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "LimbTypes.h"
#include "LimbCampaign.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;

UENUM(BlueprintType)
enum class ELimbLifeForm : uint8 { Axolotl, ShoreCrab, TreeFrog, WaterDragon };

USTRUCT(BlueprintType)
struct ERASHUJAM_API FLimbStageProgress
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Limb") int32 Total = 0;
    UPROPERTY(BlueprintReadOnly, Category="Limb") int32 Collected = 0;
    UPROPERTY(BlueprintReadOnly, Category="Limb") int32 Remaining = 0;
    UPROPERTY(BlueprintReadOnly, Category="Limb") float Progress = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Limb") TMap<ELimbType, int32> AvailableByType;
    UPROPERTY(BlueprintReadOnly, Category="Limb") TMap<ELimbType, int32> CollectedByType;

    void Register(ELimbType Type);
    void Record(ELimbType Type);
    bool IsComplete() const { return Total > 0 && Collected == Total; }
};

UCLASS(BlueprintType)
class ERASHUJAM_API ULimbFormData : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") ELimbLifeForm Form = ELimbLifeForm::Axolotl;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") TObjectPtr<UStaticMesh> StaticBody;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") TObjectPtr<USkeletalMesh> SkeletalBody;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") TObjectPtr<UAnimSequence> Idle;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") TObjectPtr<UAnimSequence> Walk;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") FTransform BodyTransform;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") TArray<FLimbSlotData> Slots;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form") TArray<TObjectPtr<ULimbDataAsset>> RewardCatalog;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form", meta=(ClampMin="1")) float WalkSpeed = 85.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Form", meta=(ClampMin="0")) float JumpSpeed = 0.f;
};

UCLASS(Blueprintable)
class ERASHUJAM_API ALimbPickup : public AActor
{
    GENERATED_BODY()

public:
    ALimbPickup();
    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb") ELimbLifeForm Form = ELimbLifeForm::Axolotl;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb") TObjectPtr<ULimbDataAsset> LimbAsset;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb") FLimbData LimbOverride;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb") FName InstanceId;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb") FTransform VisualTransform;

    UFUNCTION(BlueprintPure, Category="Limb") FLimbData GetPickupData() const;
    FName GetRunId() const;

private:
    UPROPERTY(VisibleAnywhere, Category="Limb") TObjectPtr<USphereComponent> Root;
    UPROPERTY(VisibleAnywhere, Category="Limb") TObjectPtr<UStaticMeshComponent> StaticVisual;
    UPROPERTY(VisibleAnywhere, Category="Limb") TObjectPtr<USkeletalMeshComponent> SkeletalVisual;
};

UCLASS(BlueprintType)
class ERASHUJAM_API ULimbHistorySave : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Limb") TMap<ELimbType, int32> LifetimeCollected;
    UPROPERTY(BlueprintReadOnly, SaveGame, Category="Limb") TSet<FGuid> RecordedRuns;
    UFUNCTION(BlueprintCallable, Category="Limb") bool AccumulateRun(FGuid RunId, const TMap<ELimbType, int32>& Totals);

};
