#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Components/Button.h"
#include "LimbUpgradeWidget.generated.h"

class ULimbManagerComponent;
class UCanvasPanel;
class UTextBlock;
class IInputProcessor;

UCLASS()
class ULimbCollectionWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void UpdateCounts(const ULimbManagerComponent& Manager);

protected:
    virtual void NativeOnInitialized() override;

private:
    UPROPERTY() TObjectPtr<UTextBlock> Counter;
};

UCLASS()
class ULimbUpgradeButton : public UButton
{
    GENERATED_BODY()

public:
    void BindAction(TFunction<void()> InAction);
    void BindDoubleClickAction(TFunction<void()> InAction);

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    TFunction<void()> Action;
    TFunction<void()> DoubleClickAction;
    UFUNCTION() void RunAction();
    FReply HandleDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event);
};

UCLASS(Blueprintable)
class ERASHUJAM_API ULimbUpgradeWidget : public UCommonActivatableWidget
{
    GENERATED_BODY()

public:
    ULimbUpgradeWidget(const FObjectInitializer& ObjectInitializer);
    void SetManager(ULimbManagerComponent* InManager);

protected:
    UPROPERTY(BlueprintReadOnly, Category="Limb") TObjectPtr<ULimbManagerComponent> Manager;
    UPROPERTY(EditDefaultsOnly, Category="Limb") bool bUseNativeLayout = true;

    UFUNCTION(BlueprintImplementableEvent, Category="Limb") void OnLimbUpgradeStateChanged();

    virtual void NativeOnActivated() override;
    virtual void NativeOnDeactivated() override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    friend class FLimbSlotShortcutInputProcessor;
    UPROPERTY() TObjectPtr<UCanvasPanel> Canvas;
    TSharedPtr<IInputProcessor> SlotShortcutInput;
    bool HandleSlotShortcut(const FKeyEvent& Event);
    void UnregisterSlotShortcutInput();
    UFUNCTION() void Refresh();
    void ShowCards();
    void ShowPlacement();
};
