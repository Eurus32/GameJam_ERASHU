#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Components/Button.h"
#include "LimbUpgradeWidget.generated.h"

class ULimbManagerComponent;
class UCanvasPanel;

UCLASS()
class ULimbUpgradeButton : public UButton
{
    GENERATED_BODY()

public:
    void BindAction(TFunction<void()> InAction);

private:
    TFunction<void()> Action;
    UFUNCTION() void RunAction();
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
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    UPROPERTY() TObjectPtr<UCanvasPanel> Canvas;
    UFUNCTION() void Refresh();
    void ShowCards();
    void ShowPlacement();
};
