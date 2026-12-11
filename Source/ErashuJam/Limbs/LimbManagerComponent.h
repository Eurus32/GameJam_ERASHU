#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineBaseTypes.h"
#include "LimbTypes.h"
#include "LimbManagerComponent.generated.h"

class APlayerController;
class APawn;
class UInputComponent;
class ULimbSlotComponent;
class ULimbUpgradeWidget;
class UMeshComponent;
class USceneComponent;
class USkeletalMeshComponent;
class SWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLimbStatsChanged, FLimbStats, Modifiers);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLimbUpgradeFinished, bool, bPlaced, FName, LimbId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLimbUpgradeChanged);

USTRUCT()
struct FAttachedLimb
{
    GENERATED_BODY()

    UPROPERTY() FLimbData Data;
    UPROPERTY() TObjectPtr<UMeshComponent> Mesh;
};

UCLASS(ClassGroup=(Limb), meta=(BlueprintSpawnableComponent))
class ERASHUJAM_API ULimbManagerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    ULimbManagerComponent();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb", meta=(ClampMin="0"))
    int32 MaxLimbs = 24;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb")
    TArray<TObjectPtr<ULimbDataAsset>> Catalog;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb|Prototype")
    TObjectPtr<UStaticMesh> PrototypeTorsoMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb|Prototype")
    FTransform PrototypeTorsoTransform;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb|Prototype")
    bool bEnablePrototypeInput = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb|Prototype")
    bool bUsePrototypeTorso = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb|Prototype")
    TArray<FLimbSlotData> PrototypeRootSlots;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb|Stats")
    bool bApplyCharacterMovementSpeed = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limb|UI")
    TSubclassOf<ULimbUpgradeWidget> UpgradeWidgetClass;

    UPROPERTY(BlueprintAssignable, Category="Limb") FLimbStatsChanged OnStatsChanged;
    UPROPERTY(BlueprintAssignable, Category="Limb") FLimbUpgradeFinished OnUpgradeFinished;
    UPROPERTY(BlueprintAssignable, Category="Limb") FLimbUpgradeChanged OnUpgradeChanged;

    UFUNCTION(BlueprintCallable, Category="Limb") bool BeginLimbUpgrade();
    UFUNCTION(BlueprintCallable, Category="Limb") TArray<FLimbData> GenerateLimbOptions() const;
    UFUNCTION(BlueprintCallable, Category="Limb") bool SelectLimb(int32 OptionIndex);
    UFUNCTION(BlueprintCallable, Category="Limb") bool PreviewLimb(FName SlotId);
    UFUNCTION(BlueprintCallable, Category="Limb") bool ConfirmPlacement();
    UFUNCTION(BlueprintCallable, Category="Limb") void CancelPlacement();
    UFUNCTION(BlueprintCallable, Category="Limb") void BackToOptions();
    UFUNCTION(BlueprintCallable, Category="Limb") bool AttachLimb(const FLimbData& Data, FName SlotId);
    UFUNCTION(BlueprintCallable, Category="Limb") bool RemoveLimb(FName SlotId);
    UFUNCTION(BlueprintCallable, Category="Limb") bool RegisterSlot(ULimbSlotComponent* Slot);
    UFUNCTION(BlueprintCallable, Category="Limb") bool UnregisterSlot(FName SlotId);
    UFUNCTION(BlueprintCallable, Category="Limb") void RecalculateCharacterStats();
    UFUNCTION(BlueprintPure, Category="Limb") bool CanAttachLimb(const FLimbData& Data, FName SlotId) const;
    UFUNCTION(BlueprintPure, Category="Limb") TArray<ULimbSlotComponent*> GetAvailableSlots(const FLimbData& Data) const;
    UFUNCTION(BlueprintPure, Category="Limb") TArray<ULimbSlotComponent*> GetSlots() const;
    UFUNCTION(BlueprintPure, Category="Limb") bool IsSlotOccupied(FName SlotId) const;
    UFUNCTION(BlueprintPure, Category="Limb") FLimbStats GetLimbModifiers() const { return CurrentModifiers; }
    UFUNCTION(BlueprintPure, Category="Limb") TArray<FLimbData> GetCurrentOptions() const { return Options; }
    UFUNCTION(BlueprintPure, Category="Limb") int32 GetSelectedOption() const { return SelectedOption; }
    UFUNCTION(BlueprintPure, Category="Limb") FName GetPreviewSlot() const { return PreviewSlot; }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    friend class ULimbSlotComponent;
    UPROPERTY() TMap<FName, TObjectPtr<ULimbSlotComponent>> Slots;
    UPROPERTY() TMap<FName, FAttachedLimb> AttachedLimbs;
    UPROPERTY() TArray<FLimbData> Options;
    UPROPERTY() TObjectPtr<UMeshComponent> PreviewMesh;
    UPROPERTY() TObjectPtr<ULimbUpgradeWidget> UpgradeWidget;
    UPROPERTY() TObjectPtr<UInputComponent> DebugInput;
    UPROPERTY() TObjectPtr<UMeshComponent> PrototypeTorso;
    UPROPERTY() TArray<TObjectPtr<ULimbSlotComponent>> PrototypeSlots;
    TWeakObjectPtr<USkeletalMeshComponent> HiddenCharacterMesh;
    TWeakObjectPtr<APlayerController> UpgradeController;
    TWeakObjectPtr<APlayerController> DebugController;
    TWeakPtr<SWidget> PreviousFocus;
    FLimbStats CurrentModifiers;
    float AppliedSpeedBonus = 0.f;
    int32 SelectedOption = INDEX_NONE;
    FName PreviewSlot;
    bool bOwnsPause = false;
    bool bUpgradeOpen = false;
    bool bHadMouseCursor = false;
    bool bViewportIgnoredInput = false;
    bool bViewportHidCursorDuringCapture = false;
    EMouseCaptureMode PreviousCaptureMode = EMouseCaptureMode::NoCapture;
    EMouseLockMode PreviousLockMode = EMouseLockMode::DoNotLock;

    UFUNCTION() void HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);
    void TriggerPrototypeUpgrade();
    void SetDebugController(APlayerController* Controller);
    APlayerController* GetLocalController() const;
    void ClearPreview();
    void FinishUpgrade(bool bPlaced, FName LimbId, bool bNotify = true);
    void DestroyMountedLimb(FName SlotId);
    void HandleSlotDestroyed(FName SlotId);
    bool MountLimb(const FLimbData& Data, FName SlotId, UMeshComponent* ExistingVisual);
    void SetupPrototypeTorso();
    UMeshComponent* CreateVisual(const FLimbData& Data, USceneComponent* Parent, bool bPreview);
    TArray<TObjectPtr<ULimbSlotComponent>> RegisterPrototypeSlots(USceneComponent* Parent);
};
