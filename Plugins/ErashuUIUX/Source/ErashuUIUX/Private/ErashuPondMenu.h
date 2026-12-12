#pragma once
#include "Widgets/Layout/SScaleBox.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ErashuPondStyle.h"

class SErashuPondMenu : public SCompoundWidget
{
  public:
    SLATE_BEGIN_ARGS(SErashuPondMenu) {}
    SLATE_ARGUMENT(UErashuWorkbenchOverlay *, Owner) SLATE_END_ARGS() TWeakObjectPtr<UErashuWorkbenchOverlay> Owner;
    FSlateBrush Background;
    FButtonStyle Primary, Secondary;
    TSharedPtr<SButton> First;
    int32 Confirm = 0;
    int32 Page() const
    {
        return Owner.IsValid() ? Owner->GetScreen() : -1;
    }
    void Focus()
    {
        if (First)
            FSlateApplication::Get().SetKeyboardFocus(First);
    }
    void Enter()
    {
        Confirm = 0;
        Focus();
    }
    FString Title() const
    {
        if (Confirm == 1)
            return TEXT("Görüşürüz?");
        if (Confirm == 2)
            return TEXT("Ana menü?");
        return Page() == 4 ? TEXT("Tur bitti") : Page() == 2 ? TEXT("Bir nefes al") : TEXT("Eksik\nParça");
    }
    FString Subtitle() const
    {
        if (Confirm == 1)
            return TEXT("Oyundan çıkmak istiyor musun?");
        if (Confirm == 2)
            return TEXT("Oyna ile yeni bir tur başlayacak.");
        if (Page() == 4 && Owner.IsValid())
        {
            auto *HUD = Cast<UUserWidget>(Owner->Legacy->GetWidgetFromName("HUD"));
            if (auto *Level = HUD ? Cast<UTextBlock>(HUD->GetWidgetFromName("LevelText")) : nullptr)
                return Level->GetText().ToString();
            if (auto *Rich = HUD ? Cast<URichTextBlock>(HUD->GetWidgetFromName("LevelText")) : nullptr)
                return Rich->GetText().ToString();
        }
        return Page() == 2 ? TEXT("Hazır olduğunda devam edelim.") : TEXT("Her parça yeni bir olasılık.");
    }
    FString Caption(int32 I) const
    {
        if (Confirm)
            return I == 0 ? (Confirm == 1 ? TEXT("Çıkış yap") : TEXT("Ana menüye dön")) : TEXT("Vazgeç");
        if (I == 0)
            return Page() == 4 ? TEXT("Tekrar dene") : Page() == 2 ? TEXT("Devam et") : TEXT("Oyna");
        if (I == 1)
            return Page() == 4 ? TEXT("Ana menü") : TEXT("Ayarlar");
        return Page() == 2 ? TEXT("Ana menü") : TEXT("Çıkış");
    }
    FReply Action(int32 I)
    {
        if (!Owner.IsValid())
            return FReply::Handled();
        if (Confirm)
        {
            int32 Choice = Confirm;
            Confirm = 0;
            if (I == 0)
            {
                if (Choice == 1)
                    UKismetSystemLibrary::QuitGame(Owner.Get(), Owner->GetOwningPlayer(), EQuitPreference::Quit, false);
                else
                    Owner->ShowScreen(0);
            }
            return FReply::Handled();
        }
        if (I == 0)
            Owner->ShowScreen(1);
        else if (Page() == 4)
            Owner->ShowScreen(0);
        else if (I == 1)
            Owner->ShowScreen(5);
        else
            Confirm = Page() == 2 ? 2 : 1;
        return FReply::Handled();
    }
    void Construct(const FArguments &A)
    {
        Owner = A._Owner;
        Background.SetResourceObject(
            LoadObject<UTexture2D>(nullptr, TEXT("/Game/UIUX/PondTheme/Art/T_PondMenu.T_PondMenu")));
        Background.ImageSize = FVector2D(1672, 941);
        Primary =
            FButtonStyle()
                .SetNormal(
                    FSlateRoundedBoxBrush(ErashuPond::Coral(), 28.f, ErashuPond::Cream().CopyWithNewOpacity(.4), 2.f))
                .SetHovered(FSlateRoundedBoxBrush(ErashuPond::Color(TEXT("FFAD94")), 28.f, ErashuPond::Cream(), 2.f))
                .SetPressed(FSlateRoundedBoxBrush(ErashuPond::Color(TEXT("D66D60")), 28.f))
                .SetNormalPadding(FMargin(20, 8))
                .SetPressedPadding(FMargin(20, 10, 20, 6));
        Secondary = FButtonStyle()
                        .SetNormal(FSlateRoundedBoxBrush(FLinearColor::Transparent, 24.f))
                        .SetHovered(FSlateRoundedBoxBrush(ErashuPond::Forest().CopyWithNewOpacity(.75), 24.f,
                                                          ErashuPond::Coral(), 1.f))
                        .SetPressed(FSlateRoundedBoxBrush(ErashuPond::Forest(), 24.f))
                        .SetNormalPadding(FMargin(20, 8))
                        .SetPressedPadding(FMargin(20, 10, 20, 6));
        auto List = SNew(SVerticalBox);
        List->AddSlot()
            .AutoHeight()[SNew(STextBlock)
                              .Text_Lambda([this] { return FText::FromString(Title()); })
                              .Font_Lambda([this] { return ErashuPond::Font(Page() == 0 && !Confirm ? 74 : 54, true); })
                              .ColorAndOpacity(ErashuPond::Cream())
                              .LineHeightPercentage(.80f)];
        List->AddSlot().AutoHeight().Padding(0, 18, 0,
                                             30)[SNew(STextBlock)
                                                     .Text_Lambda([this] { return FText::FromString(Subtitle()); })
                                                     .Font(ErashuPond::Font(21))
                                                     .ColorAndOpacity(ErashuPond::Cream().CopyWithNewOpacity(.85))
                                                     .WrapTextAt(360)];
        for (int32 I = 0; I < 3; ++I)
        {
            TSharedPtr<SButton> Button;
            List->AddSlot().AutoHeight().Padding(
                0, 0, 0, 10)[SNew(SBox).WidthOverride(310).HeightOverride(68).Visibility_Lambda([this, I] {
                return I == 2 && (Confirm || Page() == 4) ? EVisibility::Collapsed : EVisibility::Visible;
            })[SAssignNew(Button, SButton)
                   .ButtonStyle(I == 0 ? &Primary : &Secondary)
                   .HAlign(HAlign_Center)
                   .VAlign(VAlign_Center)
                   .OnClicked_Lambda([this, I] {
                       return Action(I);
                   })[SNew(STextBlock)
                          .Text_Lambda([this, I] { return FText::FromString(Caption(I)); })
                          .Font(ErashuPond::Font(28, true))
                          .ColorAndOpacity(I == 0 ? ErashuPond::Forest() : ErashuPond::Cream())]]];
            if (I == 0)
                First = Button;
        }
        auto MenuLayout = SNew(SOverlay) + SOverlay::Slot()
                                               .HAlign(HAlign_Left)
                                               .VAlign(VAlign_Center)
                                               .Padding(112, 0, 0, 0)[SNew(SBox).WidthOverride(410)[List]];
        auto SizedLayout = SNew(SBox).WidthOverride(1280).HeightOverride(720)[MenuLayout];
        ChildSlot[SNew(SOverlay) +
                  SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[SNew(SImage).Image(&Background)]] +
                  SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SizedLayout]]];
    }
    virtual bool SupportsKeyboardFocus() const override
    {
        return true;
    }
};
