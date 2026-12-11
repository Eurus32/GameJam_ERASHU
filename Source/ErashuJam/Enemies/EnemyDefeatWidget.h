#pragma once

#include "Blueprint/UserWidget.h"
#include "Engine/EngineBaseTypes.h"
#include "EnemyDefeatWidget.generated.h"

UCLASS()
class UEnemyDefeatWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void ActivateDefeatInput();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    UFUNCTION() void RestartLevel();
    void RestoreGameplayInput();

    EMouseCaptureMode PreviousCaptureMode = EMouseCaptureMode::NoCapture;
    EMouseLockMode PreviousLockMode = EMouseLockMode::DoNotLock;
    bool bDefeatInputActive = false;
    bool bPreviousIgnoreInput = false;
    bool bPreviousHideCursorDuringCapture = false;
    bool bPreviousShowCursor = false;
    bool bOwnsPause = false;
    bool bRestartRequested = false;
};
