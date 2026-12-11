#include "LimbUpgradeWidget.h"

#include "LimbManagerComponent.h"
#include "LimbSlotComponent.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Brushes/SlateRoundedBoxBrush.h"

#define LOCTEXT_NAMESPACE "LimbUpgrade"

namespace
{
const FLinearColor PanelColor(.027f, .042f, .057f, .98f);
const FLinearColor TextColor(.91f, .96f, .97f);
const FLinearColor Green(.13f, .43f, .25f);
const FLinearColor Red(.48f, .12f, .16f);
const FLinearColor Yellow(.94f, .70f, .23f);

UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size, FLinearColor Color = TextColor)
{
    UTextBlock* Label = Tree->ConstructWidget<UTextBlock>();
    Label->SetText(Text);
    Label->SetColorAndOpacity(FSlateColor(Color));
    FSlateFontInfo Font = Label->GetFont();
    Font.Size = Size;
    Label->SetFont(Font);
    return Label;
}

ULimbUpgradeButton* MakeButton(UWidgetTree* Tree, const FText& Label, FLinearColor Color, TFunction<void()> Action,
    int32 FontSize = 15, FLinearColor Foreground = TextColor)
{
    ULimbUpgradeButton* Button = Tree->ConstructWidget<ULimbUpgradeButton>();
    Button->SetBackgroundColor(Color);
    Button->AddChild(MakeText(Tree, Label, FontSize, Foreground));
    Button->BindAction(MoveTemp(Action));
    return Button;
}

UBorder* MakePanel(UWidgetTree* Tree, UWidget* Content, FMargin Padding, FLinearColor Color = PanelColor)
{
    UBorder* Border = Tree->ConstructWidget<UBorder>();
    Border->SetBrushColor(Color);
    Border->SetPadding(Padding);
    Border->AddChild(Content);
    return Border;
}

FText LimbTypeName(ELimbType Type)
{
    switch (Type)
    {
        case ELimbType::Arm: return LOCTEXT("Arm", "Kol");
        case ELimbType::Leg: return LOCTEXT("Leg", "Bacak");
        case ELimbType::Head: return LOCTEXT("Head", "Kafa");
        case ELimbType::Torso: return LOCTEXT("Torso", "Gövde");
        case ELimbType::Wing: return LOCTEXT("Wing", "Kanat");
        case ELimbType::DragonWing: return LOCTEXT("DragonWing", "Ejder Kanadı");
    }
    return FText::GetEmpty();
}

FText RarityName(ELimbRarity Rarity)
{
    switch (Rarity)
    {
        case ELimbRarity::Common: return LOCTEXT("Common", "Yaygın");
        case ELimbRarity::Uncommon: return LOCTEXT("Uncommon", "Sıra dışı");
        case ELimbRarity::Rare: return LOCTEXT("Rare", "Nadir");
        case ELimbRarity::Epic: return LOCTEXT("Epic", "Destansı");
        case ELimbRarity::Legendary: return LOCTEXT("Legendary", "Efsanevi");
    }
    return FText::GetEmpty();
}

FText FormatModifiers(const FLimbStats& Stats)
{
    TArray<FText> Lines;
    const auto Add = [&Lines](const FText& Name, float Value)
    {
        if (Value != 0.f)
        {
            Lines.Add(FText::Format(LOCTEXT("Modifier", "{0}  {1}{2}"), Name,
                Value > 0.f ? FText::FromString(TEXT("+")) : FText::GetEmpty(), FText::AsNumber(Value)));
        }
    };
    Add(LOCTEXT("Damage", "Hasar"), Stats.Damage);
    Add(LOCTEXT("MoveSpeed", "Hareket hızı"), Stats.MovementSpeed);
    Add(LOCTEXT("Health", "Maks. sağlık"), Stats.Health);
    Add(LOCTEXT("AttackSpeed", "Saldırı hızı"), Stats.AttackSpeed);
    Add(LOCTEXT("AttackRange", "Menzil"), Stats.AttackRange);
    return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

UWidget* MakeIllustration(UWidgetTree* Tree, const FLimbData& Data)
{
    UImage* Image = Tree->ConstructWidget<UImage>();
    if (IsValid(Data.Icon))
    {
        Image->SetBrushFromTexture(Data.Icon);
    }
    else
    {
        const bool bHead = Data.Type == ELimbType::Head;
        FSlateRoundedBoxBrush Brush(FLinearColor(.29f, .67f, .67f), bHead ? 32.f : 12.f);
        Image->SetBrush(Brush);
        if (!bHead)
        {
            Image->SetRenderTransformAngle(Data.Type == ELimbType::Arm ? -32.f : 17.f);
        }
    }
    USizeBox* Size = Tree->ConstructWidget<USizeBox>();
    Size->SetWidthOverride(IsValid(Data.Icon) || Data.Type == ELimbType::Head ? 64 : 26);
    Size->SetHeightOverride(64);
    Size->AddChild(Image);
    return Size;
}
}

void ULimbUpgradeButton::BindAction(TFunction<void()> InAction)
{
    Action = MoveTemp(InAction);
    OnClicked.AddUniqueDynamic(this, &ThisClass::RunAction);
}

void ULimbUpgradeButton::RunAction()
{
    if (Action)
    {
        Action();
    }
}

ULimbUpgradeWidget::ULimbUpgradeWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetIsFocusable(true);
    bSupportsActivationFocus = false;
}

void ULimbUpgradeWidget::SetManager(ULimbManagerComponent* InManager)
{
    Manager = InManager;
    if (bUseNativeLayout)
    {
        Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
        WidgetTree->RootWidget = Canvas;
    }
}

void ULimbUpgradeWidget::NativeOnActivated()
{
    Super::NativeOnActivated();
    if (IsValid(Manager))
    {
        Manager->OnUpgradeChanged.AddUniqueDynamic(this, &ThisClass::Refresh);
    }
}

void ULimbUpgradeWidget::NativeOnDeactivated()
{
    if (IsValid(Manager))
    {
        Manager->OnUpgradeChanged.RemoveDynamic(this, &ThisClass::Refresh);
    }
    Super::NativeOnDeactivated();
}

FReply ULimbUpgradeWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (Event.GetKey() == EKeys::Escape && IsValid(Manager))
    {
        if (Manager->GetSelectedOption() == INDEX_NONE)
        {
            Manager->CancelPlacement();
        }
        else
        {
            Manager->BackToOptions();
        }
        return FReply::Handled();
    }
    return Super::NativeOnKeyDown(Geometry, Event);
}

void ULimbUpgradeWidget::Refresh()
{
    if (Canvas)
    {
        Canvas->ClearChildren();
        if (Manager->GetSelectedOption() == INDEX_NONE)
        {
            ShowCards();
        }
        else
        {
            ShowPlacement();
        }
        if (APlayerController* Controller = GetOwningPlayer())
        {
            SetUserFocus(Controller);
        }
    }
    OnLimbUpgradeStateChanged();
}

void ULimbUpgradeWidget::ShowCards()
{
    UVerticalBox* Body = WidgetTree->ConstructWidget<UVerticalBox>();
    Body->AddChildToVerticalBox(MakeText(WidgetTree, Manager->GetFormLevel() > 1
        ? LOCTEXT("EvolvedChoose", "Evrilmiş form · Geliştirme")
        : LOCTEXT("Choose", "Bir uzuv seç"), 28));
    UHorizontalBox* Cards = WidgetTree->ConstructWidget<UHorizontalBox>();
    Body->AddChildToVerticalBox(Cards)->SetPadding(FMargin(0, 16, 0, 16));

    const TArray<FLimbData> Options = Manager->GetCurrentOptions();
    for (int32 Index = 0; Index < Options.Num(); ++Index)
    {
        const FLimbData& Data = Options[Index];
        UVerticalBox* Card = WidgetTree->ConstructWidget<UVerticalBox>();
        Card->AddChildToVerticalBox(MakeIllustration(WidgetTree, Data))->SetHorizontalAlignment(HAlign_Center);
        Card->AddChildToVerticalBox(MakeText(WidgetTree, Data.DisplayName, 22))->SetPadding(FMargin(0, 10, 0, 2));
        Card->AddChildToVerticalBox(MakeText(WidgetTree, FText::Format(LOCTEXT("TypeAndRarity", "{0} • {1}"),
            LimbTypeName(Data.Type), RarityName(Data.Rarity)), 14, FLinearColor(.48f, .81f, .78f)));
        UTextBlock* Description = MakeText(WidgetTree, Data.Description, 14);
        Description->SetAutoWrapText(true);
        Card->AddChildToVerticalBox(Description)->SetPadding(FMargin(0, 8, 0, 8));
        Card->AddChildToVerticalBox(MakeText(WidgetTree, FormatModifiers(Data.Modifiers), 15));
        ULimbUpgradeButton* Pick = MakeButton(WidgetTree, LOCTEXT("Pick", "Seç"), Green, [this, Index]
        {
            Manager->SelectLimb(Index);
        });
        Pick->SetIsEnabled(!Manager->GetUpgradeSlots(Data).IsEmpty());
        Card->AddChildToVerticalBox(Pick)->SetPadding(FMargin(0, 12, 0, 0));
        USizeBox* Width = WidgetTree->ConstructWidget<USizeBox>();
        Width->SetWidthOverride(202.f);
        Width->AddChild(MakePanel(WidgetTree, Card, FMargin(14), FLinearColor(.07f, .11f, .14f)));
        Cards->AddChild(Width);
    }

    if (const ELimbFusion Fusion = Manager->GetAvailableFusion(); Fusion != ELimbFusion::None)
    {
        const FText Label = Fusion == ELimbFusion::DragonWing
            ? LOCTEXT("FuseDragonWing", "2 kanadı Ejder Kanadına dönüştür")
            : Manager->CountMountedType(ELimbType::Arm) == 5
                ? LOCTEXT("FuseWing", "5 kolu kanada dönüştür")
                : LOCTEXT("FuseSecondWing", "4 takılı kol + yeni kol ödülü ile ikinci kanadı oluştur");
        Body->AddChildToVerticalBox(MakeButton(WidgetTree, Label, Green, [this]
        {
            Manager->ConfirmFusion();
        }))->SetPadding(FMargin(0, 0, 0, 10));
    }
    if (Manager->CountMountedType(ELimbType::Wing) > 0 || Manager->CountMountedType(ELimbType::DragonWing) > 0)
    {
        Body->AddChildToVerticalBox(MakeText(WidgetTree, LOCTEXT("WingControl", "Q · Kanat hamlesi"), 14));
    }

    Body->AddChildToVerticalBox(MakeButton(WidgetTree, LOCTEXT("Cancel", "Vazgeç"), Red, [this]
    {
        Manager->CancelPlacement();
    }))->SetHorizontalAlignment(HAlign_Right);

    UCanvasPanelSlot* Center = Canvas->AddChildToCanvas(MakePanel(WidgetTree, Body, FMargin(22)));
    Center->SetAnchors(FAnchors(.5f));
    Center->SetAlignment(FVector2D(.5f));
    Center->SetAutoSize(true);
}

void ULimbUpgradeWidget::ShowPlacement()
{
    const TArray<FLimbData> Options = Manager->GetCurrentOptions();
    const int32 Selected = Manager->GetSelectedOption();
    if (!Options.IsValidIndex(Selected))
    {
        return;
    }
    const FLimbData& Data = Options[Selected];
    UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>();
    Panel->AddChildToVerticalBox(MakeText(WidgetTree, Data.DisplayName, 23));
    Panel->AddChildToVerticalBox(MakeText(WidgetTree, LOCTEXT("SlotPrompt", "Bir bağlantı noktası seç"), 14));
    UScrollBox* List = WidgetTree->ConstructWidget<UScrollBox>();
    USizeBox* ListSize = WidgetTree->ConstructWidget<USizeBox>();
    ListSize->SetWidthOverride(222.f);
    ListSize->SetMaxDesiredHeight(270.f);
    ListSize->AddChild(List);
    Panel->AddChildToVerticalBox(ListSize)->SetPadding(FMargin(0, 10, 0, 10));

    TArray<FVector2D> MarkerPositions;
    for (const ULimbSlotComponent* LimbSlot : Manager->GetSlots())
    {
        const FName Id = LimbSlot->GetRuntimeId();
        const bool bSelected = Manager->GetPreviewSlot() == Id;
        const bool bAvailable = Manager->CanPlaceUpgradeAt(Data, Id);
        const bool bOccupied = Manager->IsSlotOccupied(Id);
        const FLinearColor Color = bSelected ? Yellow : bAvailable ? Green : Red;
        const FLinearColor Foreground = bSelected ? FLinearColor::Black : TextColor;
        const FText State = bSelected ? LOCTEXT("Selected", "Seçili") : bAvailable
            ? (bOccupied ? LOCTEXT("Replace", "Değiştir") : LOCTEXT("Available", "Boş"))
            : bOccupied ? LOCTEXT("Occupied", "Dolu") : LOCTEXT("Incompatible", "Uyumsuz");
        const FText Label = FText::Format(LOCTEXT("SlotLabel", "{0} · {1}"), FText::FromName(Id), State);
        const auto Select = [this, Id, bAvailable]
        {
            if (bAvailable)
            {
                Manager->PreviewLimb(Id);
            }
        };
        List->AddChild(MakeButton(WidgetTree, Label, Color, Select, 12, Foreground));

        FVector2D Position;
        if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
            GetOwningPlayer(), LimbSlot->GetComponentLocation(), Position, true))
        {
            const FVector2D Anchor = Position;
            for (int32 Attempt = 0; Attempt < 12; ++Attempt)
            {
                if (!MarkerPositions.ContainsByPredicate([&Position](const FVector2D& Existing)
                    { return FVector2D::DistSquared(Existing, Position) < FMath::Square(25.f); }))
                {
                    break;
                }
                const float Angle = Attempt * UE_PI / 4.f;
                Position = Anchor + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (25.f + 2.f * Attempt);
            }
            MarkerPositions.Add(Position);
            ULimbUpgradeButton* Marker = MakeButton(WidgetTree,
                FText::AsNumber(MarkerPositions.Num()), Color, Select, 12, Foreground);
            Marker->SetToolTipText(Label);
            UCanvasPanelSlot* MarkerSlot = Canvas->AddChildToCanvas(Marker);
            MarkerSlot->SetPosition(Position);
            MarkerSlot->SetSize(FVector2D(23.f));
            MarkerSlot->SetAlignment(FVector2D(.5f));
        }
    }
    ULimbUpgradeButton* Confirm = MakeButton(WidgetTree, LOCTEXT("Confirm", "Yerleştirmeyi onayla"), Green,
        [this] { Manager->ConfirmPlacement(); });
    Confirm->SetIsEnabled(!Manager->GetPreviewSlot().IsNone());
    Panel->AddChildToVerticalBox(Confirm);
    Panel->AddChildToVerticalBox(MakeButton(WidgetTree, LOCTEXT("Back", "Uzuv seçimine dön"), FLinearColor(.2f, .28f, .36f),
        [this] { Manager->BackToOptions(); }))->SetPadding(FMargin(0, 5, 0, 0));
    Panel->AddChildToVerticalBox(MakeButton(WidgetTree, LOCTEXT("Cancel", "Vazgeç"), Red,
        [this] { Manager->CancelPlacement(); }))->SetPadding(FMargin(0, 5, 0, 0));

    UCanvasPanelSlot* Side = Canvas->AddChildToCanvas(MakePanel(WidgetTree, Panel, FMargin(14)));
    Side->SetAnchors(FAnchors(1.f, .5f));
    Side->SetAlignment(FVector2D(1.f, .5f));
    Side->SetPosition(FVector2D(-18.f, 0.f));
    Side->SetAutoSize(true);
}

#undef LOCTEXT_NAMESPACE
