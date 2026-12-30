#include "StudioPawn.h"
#include "StudioFonts.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace StudioUI
{
const FLinearColor Ink(.012f,.033f,.032f,.94f);
const FLinearColor Pearl(.95f,.925f,.84f,1.f);
const FLinearColor Gold(.92f,.64f,.32f,1.f);

TSharedRef<SWidget> Label(const FString& Text, FLinearColor Colour, int32 Size=16)
{
    return SNew(STextBlock)
        .Font(UiFont(FName("Bold"), Size))
        .Justification(ETextJustify::Center)
        .AutoWrapText(false)
        .TextShapingMethod(ETextShapingMethod::FullShaping)
        .FlowDirectionPreference(EFlowDirectionPreference::Culture)
        .ColorAndOpacity(Colour).Text(FText::FromString(Text));
}

TSharedRef<SWidget> Plate(TSharedRef<SWidget> Body)
{
    static const FSlateRoundedBoxBrush Background(Ink,18.f,FLinearColor(1,1,1,.14f),1.f);
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        [ SNew(SBorder).BorderImage(&Background).Padding(6.f) [Body] ];
}

void Button(TSharedRef<SHorizontalBox> Row, FString Text, bool bActive,
    TFunction<void()> Command, FLinearColor Swatch=FLinearColor::Transparent)
{
    static const FButtonStyle Style = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor::White,12.f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor::White,12.f,Gold,1.4f))
        .SetPressed(FSlateRoundedBoxBrush(Gold,12.f));
    const FLinearColor Fill = bActive ? Gold : FLinearColor(.041f,.068f,.066f,.96f);
    TSharedRef<SHorizontalBox> Contents = SNew(SHorizontalBox);
    if (Swatch.A>0)
    {
        Contents->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
            [SNew(SBox).WidthOverride(23.f).HeightOverride(23.f)
                [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Swatch)]];
    }
    Contents->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label(Text,bActive?Ink:Pearl)];
    Row->AddSlot().AutoWidth().Padding(2,0)
        [ SNew(SBox).MinDesiredHeight(54.f).MinDesiredWidth(61.f)
            [ SNew(SButton).ButtonStyle(&Style).ButtonColorAndOpacity(Fill).ContentPadding(FMargin(15,6))
              .HAlign(HAlign_Center).VAlign(VAlign_Center).IsFocusable(false)
              .OnClicked_Lambda([Command=MoveTemp(Command)](){ Command(); return FReply::Handled(); })
              [Contents] ] ];
}
}

void AStudioPawn::ClearInterface()
{
    if (Interface.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Interface.ToSharedRef());
    Interface.Reset();
}

void AStudioPawn::DrawInterface()
{
    using namespace StudioUI;
    ClearInterface();
    UGameViewportClient* Viewport=GetWorld()->GetGameViewport();
    if (!Viewport || bClean) return;
    TSharedRef<SOverlay> Screen = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);
    // This is a direct viewport overlay, outside the UMG DPI layer.
    const TWeakObjectPtr<UGameViewportClient> WeakViewport(Viewport);
    TSharedRef<SDPIScaler> Scaled = SNew(SDPIScaler)
        .Visibility(EVisibility::SelfHitTestInvisible)
        .FlowDirectionPreference(EFlowDirectionPreference::Culture)
        .DPIScale_Lambda([WeakViewport]{
            FVector2D Size = FVector2D::ZeroVector;
            if (WeakViewport.IsValid()) WeakViewport->GetViewportSize(Size);
            return float(FMath::Clamp(FMath::Min(Size.X/1080.,Size.Y/540.),.65,3.));
        })[Screen];
    Interface=Scaled;
    Viewport->AddViewportWidgetContent(Scaled, 20);
    if (!bReady)
    {
        Screen->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [Plate(Label(TEXT("קבצי התצוגה חסרים. יש להריץ את סקריפט ההכנה של הפרויקט."),Pearl))];
        UE_LOG(LogTemp,Error,TEXT("KitchenSim: run the project build script to generate scene assets."));
        return;
    }
    TSharedRef<SHorizontalBox> Top=SNew(SHorizontalBox);
    Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(15,0,22,0)
        [Label(TEXT("KITCHEN  /  SIM"),Gold,17)];
    const TCHAR* Scenes[]={ TEXT("מטבח"),TEXT("דירה וגינה"),TEXT("בניין") };
    for (int32 I=0; I<3; ++I) Button(Top,Scenes[I],Studio.SceneId==I,[this,I]{
        if (I!=Studio.SceneId) ChooseScene(I);
        else {TakeView(0); Panel=0; DrawInterface();}
    });
    Button(Top,TEXT("מסך נקי"),false,[this]{bClean=true;DrawInterface();});
    Screen->AddSlot().VAlign(VAlign_Top).HAlign(HAlign_Center).Padding(18,14,18,0)[Plate(Top)];

    TSharedRef<SVerticalBox> Stack=SNew(SVerticalBox);
    Stack->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,9)
        [SNew(SBorder).Padding(FMargin(14,7)).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(Ink)
            .Visibility_Lambda([this]{return Notice.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible;})
            [SNew(STextBlock).ColorAndOpacity(Pearl).Font(StudioUI::UiFont(FName("Regular"),16))
                .TextShapingMethod(ETextShapingMethod::FullShaping)
                .FlowDirectionPreference(EFlowDirectionPreference::Culture)
                .Justification(ETextJustify::Center)
                .Text_Lambda([this]{return FText::FromString(Notice);})]];

    TSharedRef<SHorizontalBox> Choices=SNew(SHorizontalBox);
    if (Panel==1 || Panel==4)
    {
        const bool bViews=Panel==1;
        const int32 Count=bViews?Studio.Views.Num():Studio.Actions.Num();
        const int32 PageSize=bViews?6:3;
        const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(Count,PageSize));
        if (Pages>1)
        {
            Button(Choices,TEXT("הקודם"),false,[this,Pages]{ActionPage=(ActionPage+Pages-1)%Pages;DrawInterface();});
            Choices->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(10,0)
                [Label(FString::Printf(TEXT("%d / %d"),ActionPage+1,Pages),Gold,14)];
        }
        for (int32 I=PageSize*ActionPage; I<FMath::Min(Count,PageSize*(ActionPage+1)); ++I)
        {
            if (bViews) Button(Choices,Studio.Views[I].Label,ActiveView==I,[this,I]{
                TakeView(I); Panel=0;
                ShowMessage(bWalk?TEXT("צד שמאל לתנועה  •  צד ימין למבט חופשי"):Studio.Views[I].Label);
                DrawInterface();
            });
            else Button(Choices,Studio.Actions[I].Label,Studio.Actions[I].bOpen,[this,I]{
                ShowMessage(Studio.Toggle(I));DrawInterface();
            });
        }
        if (Pages>1) Button(Choices,TEXT("הבא"),false,[this,Pages]{ActionPage=(ActionPage+1)%Pages;DrawInterface();});
    }
    if (Panel==2)
    {
        const TCHAR* GroupNames[]={TEXT("תחתונים"),TEXT("עליונים"),TEXT("משטח")};
        for (int32 I=0;I<3;++I) Button(Choices,GroupNames[I],FinishGroup==I,[this,I]{FinishGroup=I;DrawInterface();});
        Choices->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(14)];
        const auto& Palette=FinishGroup==2?Studio.Stones:Studio.Paints;
        const int32 Current=FinishGroup==2?Studio.Stone:FinishGroup==1?Studio.Upper:Studio.Lower;
        for (int32 I=0;I<Palette.Num();++I)
            Button(Choices,Palette[I].Label,I==Current,[this,I]{
                int32& Selection=FinishGroup==2?Studio.Stone:FinishGroup==1?Studio.Upper:Studio.Lower;
                Selection=I; Illuminate(); SavePreferences(); DrawInterface();
            },Palette[I].Tint);
    }
    if (Panel==3)
    {
        const TCHAR* Names[]={TEXT("אור יום"),TEXT("שקיעה"),TEXT("ערב")};
        for (int32 I=0; I<3; ++I) Button(Choices,Names[I],Lighting==I,[this,I]{
            Lighting=I;Illuminate();SavePreferences();DrawInterface();
        });
        if (Studio.SceneId==0) Button(Choices,TEXT("תאורת משטח"),bStrip,[this]{
            bStrip=!bStrip;Illuminate();SavePreferences();DrawInterface();
        });
    }
    if (Panel==5)
    {
        const TCHAR* Modes[]={TEXT("חסכוני"),TEXT("מאוזן"),TEXT("אולטרה")};
        for (int32 I=0; I<3; ++I) Button(Choices,Modes[I],Quality==I,[this,I]{
            Tune(I);SavePreferences();DrawInterface();
        });
        if (Studio.SceneId==0) Button(Choices,TEXT("עיצוב האי"),Studio.bDecor,[this]{
            Studio.bDecor=!Studio.bDecor;Illuminate();SavePreferences();DrawInterface();
        });
        Button(Choices,TEXT("איפוס תצוגה"),false,[this]{
            TakeView(0,true); Studio.CloseAll(); Panel=0; DrawInterface();
        });
    }
    if (Panel) Stack->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,8)[Plate(Choices)];
    TSharedRef<SHorizontalBox> Tools=SNew(SHorizontalBox);
    auto Tab=[this,Tools](const TCHAR* Name,int32 Id){
        StudioUI::Button(Tools,Name,Panel==Id,[this,Id]{
            ActionPage=0;Panel=Panel==Id?0:Id;Notice.Empty();DrawInterface();
        });
    };
    Tab(TEXT("מבטים"),1);
    if (Studio.SceneId==0) Tab(TEXT("חומרים"),2);
    Tab(TEXT("תאורה"),3);
    if (!Studio.Actions.IsEmpty())
    {
        Tab(TEXT("פתיחה"),4);
        Button(Tools,TEXT("סגירת הכול"),false,[this]{Studio.CloseAll();ShowMessage(TEXT("סוגרים את כל החלקים"));DrawInterface();});
    }
    Tab(TEXT("גרפיקה"),5);
    Stack->AddSlot().AutoHeight().HAlign(HAlign_Center)[Plate(Tools)];
    Screen->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(14,0,14,14)[Stack];
}
