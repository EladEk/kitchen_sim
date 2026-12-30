#include "StudioFonts.h"
#include "Fonts/CompositeFont.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

namespace StudioUI
{
namespace
{
FString LocateFace(const TCHAR* FileName)
{
    const FString Content = FPaths::ProjectContentDir() / TEXT("Fonts") / FileName;
    if (IFileManager::Get().FileExists(*Content)) return Content;
    const FString Project = FPaths::ProjectDir() / TEXT("Fonts") / FileName;
    if (IFileManager::Get().FileExists(*Project)) return Project;
    return Content;
}

TSharedRef<const FCompositeFont> KitchenComposite()
{
    static TSharedPtr<const FCompositeFont> Cached;
    if (Cached.IsValid()) return Cached.ToSharedRef();

    // Keep the engine Roboto default for Latin labels such as KITCHEN / SIM.
    TSharedRef<FCompositeFont> Font = MakeShared<FCompositeFont>(*FCoreStyle::GetDefaultFont());

    const FString Regular = LocateFace(TEXT("NotoSansHebrew-Regular.ttf"));
    const FString Bold = LocateFace(TEXT("NotoSansHebrew-Bold.ttf"));
    const bool bHaveFaces = IFileManager::Get().FileExists(*Regular) && IFileManager::Get().FileExists(*Bold);
    if (bHaveFaces)
    {
        // UE 5.9 FTypefaceEntry takes a filename, not an FFontData object.
        FTypeface HebrewTypeface;
        HebrewTypeface.Fonts.Add(FTypefaceEntry(
            TEXT("Regular"), Regular, EFontHinting::Default, EFontLoadingPolicy::Inline));
        HebrewTypeface.Fonts.Add(FTypefaceEntry(
            TEXT("Bold"), Bold, EFontHinting::Default, EFontLoadingPolicy::Inline));

        FCompositeSubFont Hebrew;
        Hebrew.Typeface = HebrewTypeface;
        Hebrew.Cultures = TEXT("he;he-IL");
        // Hebrew block plus alphabetic presentation forms used by some shapers.
        Hebrew.CharacterRanges.Add(FInt32Range::Inclusive(0x0590, 0x05FF));
        Hebrew.CharacterRanges.Add(FInt32Range::Inclusive(0xFB1D, 0xFB4F));
        Font->SubTypefaces.Add(MoveTemp(Hebrew));

        // Any other missing glyph (punctuation shared with Hebrew UI) can fall back.
        Font->FallbackTypeface.Typeface = HebrewTypeface;
        // MakeDirty() is editor-only; Android game builds only expose HistoryRevision.
        ++Font->HistoryRevision;
#if WITH_EDITORONLY_DATA
        Font->MakeDirty();
#endif
        UE_LOG(LogTemp, Log, TEXT("KitchenSim: Hebrew UI font loaded from %s"), *Regular);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("KitchenSim: missing Noto Sans Hebrew under Content/Fonts — Hebrew labels will show tofu."));
    }

    Cached = Font;
    return Font;
}
}

FSlateFontInfo UiFont(const FName& Typeface, int32 Size)
{
    return FSlateFontInfo(KitchenComposite(), Size, Typeface);
}
}
