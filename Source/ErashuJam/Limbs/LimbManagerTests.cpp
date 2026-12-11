#if WITH_DEV_AUTOMATION_TESTS

#include "LimbManagerComponent.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "LimbSlotComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimbSingleTorsoTest, "ErashuJam.Limbs.SingleTorsoPlacement",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLimbSingleTorsoTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Transient world"), World))
    {
        return false;
    }
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    ACharacter* Character = World->SpawnActor<ACharacter>();
    if (!TestNotNull(TEXT("Character"), Character))
    {
        return false;
    }
    ULimbManagerComponent* Manager = NewObject<ULimbManagerComponent>(Character);
    Manager->RegisterComponent();
    ULimbSlotComponent* Root = NewObject<ULimbSlotComponent>(Character);
    Root->SlotId = TEXT("TestRoot");
    Root->SlotType = ELimbSlotType::Shoulder;
    Root->SetupAttachment(Character->GetRootComponent());
    Root->RegisterComponent();
    TestTrue(TEXT("Register authored slot"), Manager->RegisterSlot(Root));
    TestFalse(TEXT("Reject duplicate registration"), Manager->RegisterSlot(Root));
    TestEqual(TEXT("Three viable offers"), Manager->GenerateLimbOptions().Num(), 3);

    const auto FindLimb = [Manager](ELimbType Type) -> const FLimbData*
    {
        for (const ULimbDataAsset* Asset : Manager->Catalog)
        {
            if (IsValid(Asset) && Asset->Data.Type == Type)
            {
                return &Asset->Data;
            }
        }
        return nullptr;
    };
    const FLimbData* Leg = FindLimb(ELimbType::Leg);
    if (!TestNotNull(TEXT("Prototype leg"), Leg))
    {
        return false;
    }
    TestTrue(TEXT("Leg data asset defines a movement bonus"), Leg->Modifiers.MovementSpeed > 0.f);
    FLimbData ExtraTorso = *Leg;
    ExtraTorso.Id = TEXT("ExtraTorso");
    ExtraTorso.Type = ELimbType::Torso;
    ULimbDataAsset* ExtraTorsoAsset = NewObject<ULimbDataAsset>(Manager);
    ExtraTorsoAsset->Data = ExtraTorso;
    Manager->Catalog = { ExtraTorsoAsset };
    TestTrue(TEXT("Torso cannot be offered even when in the catalog"), Manager->GenerateLimbOptions().IsEmpty());
    TestFalse(TEXT("Direct mounting also rejects a second torso"), Manager->AttachLimb(ExtraTorso, Root->SlotId));
    FLimbData IncompatibleLeg = *Leg;
    IncompatibleLeg.CompatibleSlotTypes = { ELimbSlotType::Bottom };
    TestFalse(TEXT("Reject incompatible type"), Manager->CanAttachLimb(IncompatibleLeg, Root->SlotId));

    const float BaseSpeed = Character->GetCharacterMovement()->MaxWalkSpeed;
    TestTrue(TEXT("A leg can mount on a shoulder"), Manager->AttachLimb(*Leg, Root->SlotId));
    TestFalse(TEXT("Reject occupied slot"), Manager->AttachLimb(*Leg, Root->SlotId));
    TestEqual(TEXT("Mounted limb creates no slots"), Manager->GetSlots().Num(), 1);
    TestEqual(TEXT("Movement bonus applies"), Character->GetCharacterMovement()->MaxWalkSpeed,
        BaseSpeed + Leg->Modifiers.MovementSpeed);
    Manager->RecalculateCharacterStats();
    TestEqual(TEXT("Recalculation is idempotent"), Character->GetCharacterMovement()->MaxWalkSpeed,
        BaseSpeed + Leg->Modifiers.MovementSpeed);
    TestTrue(TEXT("Remove the mounted limb"), Manager->RemoveLimb(Root->SlotId));
    TestEqual(TEXT("Only the root slot remains"), Manager->GetSlots().Num(), 1);
    TestEqual(TEXT("Movement baseline restored"), Character->GetCharacterMovement()->MaxWalkSpeed, BaseSpeed);
    TestTrue(TEXT("Root accepts limbs again"), Manager->CanAttachLimb(*Leg, Root->SlotId));
    TestTrue(TEXT("Remount the leg"), Manager->AttachLimb(*Leg, Root->SlotId));
    Root->DestroyComponent();
    TestTrue(TEXT("Destroying an occupied slot unregisters it"), Manager->GetSlots().IsEmpty());
    TestTrue(TEXT("Offer list is empty without slots"), Manager->GenerateLimbOptions().IsEmpty());
    TestEqual(TEXT("Destroyed slot clears movement bonus"), Manager->GetLimbModifiers().MovementSpeed, 0.f);
    return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimbJamUpgradeTest, "ErashuJam.Limbs.JamUpgradeFlow",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimbJamUpgradeTest::RunTest(const FString& Parameters)
{
    UWorld* World = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType == EWorldType::Game)
        {
            World = Context.World();
            break;
        }
    }
    APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
    APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
    ULimbManagerComponent* Manager = Pawn ? Pawn->FindComponentByClass<ULimbManagerComponent>() : nullptr;
    if (!TestNotNull(TEXT("Prototype manager on the possessed Jam pawn"), Manager))
    {
        return false;
    }
    TestEqual(TEXT("Starting torso has five slots"), Manager->GetSlots().Num(), 5);
    if (!TestTrue(TEXT("External level up opens the upgrade"), Manager->BeginLimbUpgrade()))
    {
        return false;
    }
    ON_SCOPE_EXIT { Manager->CancelPlacement(); };
    TestTrue(TEXT("Upgrade pauses gameplay"), UGameplayStatics::IsGamePaused(World));
    TestFalse(TEXT("Reject opening a second upgrade"), Manager->BeginLimbUpgrade());
    const TArray<FLimbData> Options = Manager->GetCurrentOptions();
    if (!TestEqual(TEXT("Upgrade offers three limbs"), Options.Num(), 3))
    {
        return false;
    }
    const TArray<ULimbSlotComponent*> Slots = Manager->GetAvailableSlots(Options[0]);
    for (const FLimbData& Option : Options)
    {
        TestTrue(TEXT("Offer is a head, arm or leg"), Option.Type != ELimbType::Torso);
        TestEqual(TEXT("Any offered limb fits any empty default slot"), Manager->GetAvailableSlots(Option).Num(), 5);
    }
    if (Slots.IsEmpty())
    {
        AddError(TEXT("The first option has no compatible slot"));
        return false;
    }
    const FName SlotId = Slots[0]->GetRuntimeId();
    TestTrue(TEXT("Select a card"), Manager->SelectLimb(0));
    TestTrue(TEXT("Preview a slot while paused"), Manager->PreviewLimb(SlotId));
    TestFalse(TEXT("Preview leaves the slot empty"), Manager->IsSlotOccupied(SlotId));
    Manager->CancelPlacement();
    TestFalse(TEXT("Cancellation restores gameplay"), UGameplayStatics::IsGamePaused(World));
    TestFalse(TEXT("Cancellation leaves the slot empty"), Manager->IsSlotOccupied(SlotId));

    if (!TestTrue(TEXT("Open another upgrade"), Manager->BeginLimbUpgrade()))
    {
        return false;
    }
    TestTrue(TEXT("Select a new card"), Manager->SelectLimb(0));
    TestTrue(TEXT("Preview again"), Manager->PreviewLimb(SlotId));
    TestTrue(TEXT("Commit the preview"), Manager->ConfirmPlacement());
    TestTrue(TEXT("Commit occupies the slot"), Manager->IsSlotOccupied(SlotId));
    TestEqual(TEXT("Commit keeps all slots on the starting torso"), Manager->GetSlots().Num(), 5);
    TestFalse(TEXT("Commit restores gameplay"), UGameplayStatics::IsGamePaused(World));

    TestTrue(TEXT("Pause gameplay independently of the upgrade"), Controller->SetPause(true));
    TestTrue(TEXT("An external level up can open while already paused"), Manager->BeginLimbUpgrade());
    Manager->CancelPlacement();
    TestTrue(TEXT("The pre-existing pause survives cancellation"), UGameplayStatics::IsGamePaused(World));
    Controller->SetPause(false);

    Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::L, IE_Pressed, 1.f));
    Controller->PlayerTick(1.f / 60.f);
    TestEqual(TEXT("L opens the prototype upgrade through player input"), Manager->GetCurrentOptions().Num(), 3);
    Manager->CancelPlacement();
    Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::L, IE_Released, 0.f));

    return true;
}

#endif
