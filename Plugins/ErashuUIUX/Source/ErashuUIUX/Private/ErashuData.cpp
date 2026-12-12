#include "ErashuUIUX.h"
#include "Modules/ModuleManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameUserSettings.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundWaveProcedural.h"
#include "Engine/SkeletalMesh.h"
IMPLEMENT_MODULE(FDefaultModuleImpl, ErashuUIUX)
namespace
{
const TCHAR *SaveSlot = TEXT("Erashu_UIUX_Preferences_v3");
TMap<FName, FKey> DefaultKeys()
{
    return {{"MoveUp", EKeys::W},
            {"MoveDown", EKeys::S},
            {"MoveLeft", EKeys::A},
            {"MoveRight", EKeys::D},
            {"MoveUpSecondary", EKeys::Up},
            {"MoveDownSecondary", EKeys::Down},
            {"MoveLeftSecondary", EKeys::Left},
            {"MoveRightSecondary", EKeys::Right},
            {"Jump", EKeys::SpaceBar},
            {"Pause", EKeys::Escape},
            {"Assembly", EKeys::L},
            {"WingAbility", EKeys::Q},
            {"MoveTo", EKeys::LeftMouseButton}};
}
} // namespace
void FErashuPreferences::Defaults()
{
    Keys = DefaultKeys();
}
void FErashuPreferences::ClampValues()
{
    Master = FMath::Clamp(Master, 0.f, 1.f);
    Music = FMath::Clamp(Music, 0.f, 1.f);
    Effects = FMath::Clamp(Effects, 0.f, 1.f);
    Interface = FMath::Clamp(Interface, 0.f, 1.f);
    Sensitivity = FMath::Clamp(Sensitivity, .25f, 3.f);
    HudScale = FMath::Clamp(HudScale, .85f, 1.15f);
    HudOpacity = FMath::Clamp(HudOpacity, .5f, 1.f);
    Quality = FMath::Clamp(Quality, 0, 3);
    Difficulty = FMath::Clamp(Difficulty, 0, 2);
    WindowMode = FMath::Clamp(WindowMode, 0, 2);
    for (auto &Pair : DefaultKeys())
        if (!Keys.Contains(Pair.Key) || !Keys[Pair.Key].IsValid())
            Keys.Add(Pair.Key, Pair.Value);
}
bool FErashuPreferences::Same(const FErashuPreferences &O) const
{
    return FMath::IsNearlyEqual(Master, O.Master) && FMath::IsNearlyEqual(Music, O.Music) &&
           FMath::IsNearlyEqual(Effects, O.Effects) && FMath::IsNearlyEqual(Interface, O.Interface) &&
           FMath::IsNearlyEqual(Sensitivity, O.Sensitivity) && FMath::IsNearlyEqual(HudScale, O.HudScale) &&
           FMath::IsNearlyEqual(HudOpacity, O.HudOpacity) && ReducedMotion == O.ReducedMotion &&
           DamageFlash == O.DamageFlash && InvertY == O.InvertY && VSync == O.VSync && FrameLimit == O.FrameLimit &&
           Quality == O.Quality && WindowMode == O.WindowMode && Resolution == O.Resolution &&
           Difficulty == O.Difficulty && Keys.OrderIndependentCompareEqual(O.Keys);
}
void UErashuUISubsystem::Initialize(FSubsystemCollectionBase &C)
{
    Super::Initialize(C);
    Committed.Defaults();
    if (auto *S = Cast<UErashuPreferencesSave>(UGameplayStatics::LoadGameFromSlot(SaveSlot, 0)))
        if (S->SchemaVersion == 1)
            Committed = S->Preferences;
    Committed.ClampValues();
    RunDifficulty = Committed.Difficulty;
    Anatomy = LoadObject<UErashuAnatomyDefinition>(nullptr, TEXT("/Game/UIUX/Revision3/DA_Anatomy.DA_Anatomy"));
    if (!Anatomy)
    {
        Anatomy = NewObject<UErashuAnatomyDefinition>(this);
        Anatomy->BodyMesh = LoadObject<USkeletalMesh>(
            nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
        auto AddMount = [&](FName Id, const TCHAR *Label, FVector P, FName Bone, FVector Offset) {
            FErashuMountDefinition M;
            M.Id = Id;
            M.Label = FText::FromString(Label);
            M.LocalPosition = P;
            M.BoneName = Bone;
            M.BoneOffset = Offset;
            Anatomy->Mounts.Add(M);
        };
        AddMount("ShoulderL", TEXT("Sol omuz"), FVector(0, -38, 138), "upperarm_l", FVector(0, 0, 0));
        AddMount("ShoulderR", TEXT("Sağ omuz"), FVector(0, 38, 138), "upperarm_r", FVector(0, 0, 0));
        AddMount("HipL", TEXT("Sol gövde"), FVector(0, -18, 91), "pelvis", FVector(0, -19, -3));
        AddMount("HipR", TEXT("Sağ gövde"), FVector(0, 18, 91), "pelvis", FVector(0, 19, -3));
        AddMount("Chest", TEXT("Göğüs"), FVector(20, 0, 125), "spine_03", FVector(19, 0, 0));
        AddMount("Back", TEXT("Sırt"), FVector(-20, 0, 125), "spine_03", FVector(-19, 0, 0));
        auto AddLimb = [&](FName Id, const TCHAR *Name, const TCHAR *Description, FName Kind, TArray<FName> Slots) {
            FErashuLimbDefinition L;
            L.Id = Id;
            L.Name = FText::FromString(Name);
            L.Description = FText::FromString(Description);
            L.Kind = Kind;
            L.AllowedSlots = Slots;
            Anatomy->Limbs.Add(L);
        };
        AddLimb("Arm", TEXT("Eklemli kol"), TEXT("Bir hedefe daha saldırı.\nOmuz, gövde veya sırt bağlantısı."), "Arm",
                {"ShoulderL", "ShoulderR", "HipL", "HipR", "Back", "Chest"});
        AddLimb("Leg", TEXT("Hız bacağı"), TEXT("Hareket odaklı uzuv.\nSol veya sağ gövde bağlantısı."), "Leg", {});
        AddLimb("Shell", TEXT("Zırhlı kabuk"), TEXT("Savunma odaklı parça.\nGöğüs veya sırt bağlantısı."), "Shell", {});
    }
    Mix = NewObject<USoundMix>(this);
    MasterClass = LoadObject<USoundClass>(nullptr, TEXT("/Engine/EngineSounds/Master.Master"));
    MusicClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/UIUX/Revision3/Audio/SC_Music.SC_Music"));
    EffectsClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/UIUX/Revision3/Audio/SC_Effects.SC_Effects"));
    InterfaceClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/UIUX/Revision3/Audio/SC_Interface.SC_Interface"));
}
bool UErashuUISubsystem::CommitSettings(FErashuPreferences Value)
{
    Value.ClampValues();
    auto *S =
        Cast<UErashuPreferencesSave>(UGameplayStatics::CreateSaveGameObject(UErashuPreferencesSave::StaticClass()));
    S->Preferences = Value;
    if (!UGameplayStatics::SaveGameToSlot(S, SaveSlot, 0))
        return false;
    Committed = Value;
    PreviewAudio(Committed);
    OnSettingsApplied.Broadcast(Committed);
    return true;
}
void UErashuUISubsystem::PreviewAudio(const FErashuPreferences &P)
{
    if (!GetWorld() || !GetWorld()->IsGameWorld())
        return;
    if (!bMixPushed)
    {
        UGameplayStatics::PushSoundMixModifier(this, Mix);
        bMixPushed = true;
    }
    if (MasterClass)
        UGameplayStatics::SetSoundMixClassOverride(this, Mix, MasterClass, P.Master, 1, .05f, true);
    UGameplayStatics::SetSoundMixClassOverride(this, Mix, MusicClass, P.Master * P.Music, 1, .05f);
    UGameplayStatics::SetSoundMixClassOverride(this, Mix, EffectsClass, P.Master * P.Effects, 1, .05f);
    UGameplayStatics::SetSoundMixClassOverride(this, Mix, InterfaceClass, P.Master * P.Interface, 1, .05f);
}
USoundClass *UErashuUISubsystem::GetAudioClass(FName Channel) const
{
    return Channel == "Music"       ? MusicClass
           : Channel == "Effects"   ? EffectsClass
           : Channel == "Interface" ? InterfaceClass
                                    : MasterClass;
}
void UErashuUISubsystem::TestAudio(FName Channel)
{
    auto *Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(48000);
    Wave->NumChannels = 1;
    const float Duration = Channel == "Music" ? 1.6f : .35f;
    Wave->Duration = Duration;
    Wave->SoundClassObject = Channel == "Music" ? MusicClass : Channel == "Effects" ? EffectsClass : InterfaceClass;
    TArray<int16> PCM;
    PCM.SetNumZeroed(FMath::RoundToInt(Duration * 48000));
    for (int32 I = 0; I < PCM.Num(); ++I)
    {
        float T = I / 48000.f;
        float Env = FMath::Min(T / .015f, 1.f) * FMath::Min((Duration - T) / .08f, 1.f);
        float Hz = Channel == "Effects" ? 160.f : Channel == "Music" ? 330.f : 660.f;
        float Sample = FMath::Sin(2 * PI * Hz * T) + .25f * FMath::Sin(2 * PI * Hz * 1.5f * T);
        PCM[I] = int16(Sample * Env * 4500);
    }
    Wave->QueueAudio(reinterpret_cast<uint8 *>(PCM.GetData()), PCM.Num() * sizeof(int16));
    UGameplayStatics::PlaySound2D(this, Wave);
}
const FErashuLimbDefinition *UErashuUISubsystem::FindLimb(FName Id) const
{
    return Anatomy ? Anatomy->Limbs.FindByPredicate([Id](const auto &L) { return L.Id == Id; }) : nullptr;
}
const FErashuMountDefinition *UErashuUISubsystem::FindMount(FName Id) const
{
    return Anatomy ? Anatomy->Mounts.FindByPredicate([Id](const auto &P) { return P.Id == Id; }) : nullptr;
}
bool UErashuUISubsystem::CanAttach(FName Limb, FName Mount, FText &Error) const
{
    auto *L = FindLimb(Limb);
    if (!L || !FindMount(Mount))
    {
        Error = FText::FromString(TEXT("Parça veya bağlantı bulunamadı."));
        return false;
    }
    if (!L->AllowedSlots.IsEmpty() && !L->AllowedSlots.Contains(Mount))
    {
        Error = FText::FromString(TEXT("Bu uzuv bu bağlantıya uygun değil."));
        return false;
    }
    return true;
}
bool UErashuUISubsystem::CommitEquipment(const TMap<FName, FName> &Loadout, FText &Error)
{
    for (auto &P : Loadout)
        if (!CanAttach(P.Value, P.Key, Error))
            return false;
    TMap<FName, int32> Counts;
    for (auto &P : Loadout)
        Counts.FindOrAdd(P.Value)++;
    for (auto &P : Equipment)
        Counts.FindOrAdd(P.Value)--;
    int32 Added = 0;
    for (auto &P : Counts)
        Added += FMath::Max(0, P.Value);
    if (Added > Anatomy->NewPartsPerVisit)
    {
        Error = FText::FromString(TEXT("Bu seçimdeki yeni parça hakkı aşıldı."));
        return false;
    }
    Equipment = Loadout;
    FErashuEquipmentState State;
    State.Slots = Equipment;
    OnEquipmentCommitted.Broadcast(State);
    return true;
}
FName UErashuUISubsystem::FindKeyConflict(const FErashuPreferences &Draft, FName Action, FKey Key) const
{
    for (auto &Pair : Draft.Keys)
        if (Pair.Key != Action && Pair.Value == Key)
            return Pair.Key;
    return NAME_None;
}
float UErashuUISubsystem::GetDamageMultiplier() const
{
    return RunDifficulty == 0 ? .75f : RunDifficulty == 2 ? 1.35f : 1.f;
}
void UErashuUISubsystem::StartNewRun()
{
    Equipment.Empty();
    RunDifficulty = Committed.Difficulty;
    FErashuEquipmentState State;
    State.Slots = Equipment;
    OnEquipmentCommitted.Broadcast(State);
}
UInputMappingContext *UErashuUISubsystem::BuildRemappedContext(UInputMappingContext *Source)
{
    if (!Source)
        return nullptr;
    auto *Result = DuplicateObject<UInputMappingContext>(Source, this);
    Result->UnmapAll();
    auto Defaults = DefaultKeys();
    for (auto &M : Source->GetMappings())
    {
        FKey Key = M.Key;
        for (auto &D : Defaults)
            if (D.Value == Key && Committed.Keys.Contains(D.Key))
            {
                Key = Committed.Keys[D.Key];
                break;
            }
        auto &New = Result->MapKey(M.Action, Key);
        New.Triggers = M.Triggers;
        New.Modifiers = M.Modifiers;
        if (M.Action && (M.Action->GetFName() == "IA_Look" || M.Action->GetFName() == "IA_MouseLook"))
        {
            auto *Scalar = NewObject<UInputModifierScalar>(Result);
            Scalar->Scalar = FVector(Committed.Sensitivity, Committed.Sensitivity * (Committed.InvertY ? -1 : 1), 1);
            New.Modifiers.Add(Scalar);
        }
    }
    RuntimeContexts.Add(Result);
    return Result;
}
