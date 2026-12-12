#pragma once
#include "CoreMinimal.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"
namespace ErashuPond
{
inline FLinearColor Color(const TCHAR *Hex)
{
    return FLinearColor(FColor::FromHex(Hex));
}
inline FLinearColor Cream()
{
    return Color(TEXT("FFE7BC"));
}
inline FLinearColor Coral()
{
    return Color(TEXT("F18E79"));
}
inline FLinearColor Mint()
{
    return Color(TEXT("80D7C5"));
}
inline FLinearColor Forest()
{
    return Color(TEXT("153C3D"));
}
inline FSlateFontInfo Font(int32 Size, bool Title = false)
{
    static TSharedPtr<FStandaloneCompositeFont> TitleFont, BodyFont;
    auto &Family = Title ? TitleFont : BodyFont;
    if (!Family)
    {
        auto *Face = LoadObject<UObject>(nullptr, Title ? TEXT("/Game/UIUX/PondTheme/Fonts/PondTitle.PondTitle")
                                                        : TEXT("/Game/UIUX/PondTheme/Fonts/PondBody.PondBody"));
        if (!Face)
            return FCoreStyle::GetDefaultFontStyle("Bold", Size);
        Family = MakeShared<FStandaloneCompositeFont>();
        FTypefaceEntry Entry("Default");
        Entry.Font = FFontData(Face);
        Family->DefaultTypeface.Fonts.Add(Entry);
    }
    return FSlateFontInfo(Family, Size, "Default");
}
} // namespace ErashuPond
