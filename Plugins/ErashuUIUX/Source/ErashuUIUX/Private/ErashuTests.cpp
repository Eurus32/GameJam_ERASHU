#include "ErashuUIUX.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
namespace
{
UErashuUISubsystem *MakeModel()
{
    auto *GI = NewObject<UGameInstance>();
    auto *Model = NewObject<UErashuUISubsystem>(GI);
    Model->Committed.Defaults();
    Model->Anatomy = NewObject<UErashuAnatomyDefinition>(Model);
    FErashuMountDefinition L;
    L.Id = "ShoulderL";
    FErashuMountDefinition R;
    R.Id = "ShoulderR";
    FErashuMountDefinition C;
    C.Id = "Chest";
    Model->Anatomy->Mounts = {L, R, C};
    FErashuLimbDefinition Arm;
    Arm.Id = "Arm";
    Arm.AllowedSlots = {L.Id, R.Id, C.Id};
    FErashuLimbDefinition Leg;
    Leg.Id = "Leg";
    Leg.AllowedSlots = {"HipL"};
    Model->Anatomy->Limbs = {Arm, Leg};
    return Model;
}
} // namespace
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FErashuSaveTest, "Erashu.UIUX.Settings.SaveRoundTrip",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FErashuSaveTest::RunTest(const FString &)
{
    auto *Save = NewObject<UErashuPreferencesSave>();
    Save->Preferences.Defaults();
    Save->Preferences.Master = 4;
    Save->Preferences.HudScale = .1;
    Save->Preferences.Difficulty = 99;
    Save->Preferences.Keys["Assembly"] = EKeys::K;
    Save->Preferences.ClampValues();
    TestEqual("Volume clamps", Save->Preferences.Master, 1.f);
    TestEqual("HUD remains readable", Save->Preferences.HudScale, .85f);
    TestEqual("Difficulty clamps", Save->Preferences.Difficulty, 2);
    TArray<uint8> Bytes;
    TestTrue("Serialize without changing user save", UGameplayStatics::SaveGameToMemory(Save, Bytes));
    auto *Loaded = Cast<UErashuPreferencesSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    TestNotNull("Deserialize", Loaded);
    if (Loaded)
        TestTrue("Every setting and key survives round trip", Loaded->Preferences.Same(Save->Preferences));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FErashuMappingTest, "Erashu.UIUX.Settings.InputPreservesAxes",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FErashuMappingTest::RunTest(const FString &)
{
    auto *M = MakeModel();
    auto *Context = NewObject<UInputMappingContext>();
    auto *Action = NewObject<UInputAction>();
    Action->ValueType = EInputActionValueType::Axis2D;
    auto *Modifier = NewObject<UInputModifierSwizzleAxis>();
    auto &Old = Context->MapKey(Action, EKeys::W);
    Old.Modifiers.Add(Modifier);
    M->Committed.Keys["MoveUp"] = EKeys::Z;
    auto *Copy = M->BuildRemappedContext(Context);
    TestTrue("Runtime context is a distinct object", Copy != Context);
    TestEqual("Source key remains untouched", Context->GetMappings()[0].Key, EKeys::W);
    TestEqual("Mapped key changes", Copy->GetMappings()[0].Key, EKeys::Z);
    TestEqual("Swizzle modifier preserved", Copy->GetMappings()[0].Modifiers.Num(), 1);
    TestTrue("Modifier settings preserved", Copy->GetMappings()[0].Modifiers[0] == Modifier);
    TestEqual("Conflict finds existing action", M->FindKeyConflict(M->Committed, "MoveDown", EKeys::Z),
              FName("MoveUp"));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FErashuAssemblyTest, "Erashu.UIUX.Assembly.AtomicValidation",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FErashuAssemblyTest::RunTest(const FString &)
{
    auto *M = MakeModel();
    FText Error;
    TestTrue("Arm attaches at shoulder", M->CanAttach("Arm", "ShoulderL", Error));
    TestFalse("Leg rejected at shoulder", M->CanAttach("Leg", "ShoulderL", Error));
    TestFalse("Unknown mount rejected", M->CanAttach("Arm", "Unknown", Error));
    TestTrue("First part commits", M->CommitEquipment({{"ShoulderL", "Arm"}}, Error));
    TestFalse("Invalid replacement rejected", M->CommitEquipment({{"ShoulderL", "Leg"}}, Error));
    TestEqual("Rejected commit preserves existing part", M->Equipment.FindRef("ShoulderL"), FName("Arm"));
    TestTrue("Moving owned part costs no new part", M->CommitEquipment({{"ShoulderR", "Arm"}}, Error));
    TestFalse("Two new parts exceed one-part budget",
              M->CommitEquipment({{"ShoulderR", "Arm"}, {"ShoulderL", "Arm"}, {"Chest", "Arm"}}, Error));
    TestEqual("Failed batch does not partially mutate", M->Equipment.Num(), 1);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FErashuDifficultyTest, "Erashu.UIUX.Settings.DifficultyNextRun",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FErashuDifficultyTest::RunTest(const FString &)
{
    auto *M = MakeModel();
    M->RunDifficulty = 1;
    M->Committed.Difficulty = 2;
    TestEqual("Current run remains standard", M->GetDamageMultiplier(), 1.f);
    M->StartNewRun();
    TestEqual("Next run adopts difficulty", M->GetDamageMultiplier(), 1.35f);
    return true;
}
#endif
