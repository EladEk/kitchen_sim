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
    const TCHAR* Scenes[]={ TEXT("מטבח"),TEXT("דירה וגינה"),TEXT("מתחם") };
    for (int32 I=0; I<3; ++I) Button(Top,Scenes[I],Studio.SceneId==I,[this,I]{
        if (I!=Studio.SceneId) ChooseScene(I);
        else {TakeView(0); Panel=0; DrawInterface();}
    });
    if (Studio.SceneId==2 && bWalk)
    {
        Button(Top,TEXT("מעלית"),Panel==7,[this]{CallElevator();});
        Button(Top,bShowMap?TEXT("סגור מפה"):TEXT("מפה"),bShowMap,[this]{
            bShowMap=!bShowMap; DrawInterface();
        });
    }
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
    if (Panel==6 && Studio.SceneId==2)
    {
        // Floor chips, then paged apartment destinations for that floor.
        for (const FStudioFloor& Floor : Studio.Floors)
        {
            Button(Choices,Floor.Label,Studio.TourFloor==Floor.Level && ActionPage==0,[this,Level=Floor.Level]{
                Studio.SetTourFloor(Level); ActionPage=1; DrawInterface();
            });
        }
        if (ActionPage>0)
        {
            Choices->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(10)];
            TArray<const FStudioDestination*> Page;
            for (const FStudioDestination& Dest : Studio.Destinations)
                if (Dest.Floor==Studio.TourFloor) Page.Add(&Dest);
            const int32 PageSize=4;
            const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(Page.Num(),PageSize));
            const int32 PageIndex=FMath::Clamp(ActionPage-1,0,Pages-1);
            if (Pages>1) Button(Choices,TEXT("הקודם"),false,[this,Pages,PageIndex]{
                ActionPage=1+((PageIndex+Pages-1)%Pages); DrawInterface();
            });
            for (int32 I=PageSize*PageIndex; I<FMath::Min(Page.Num(),PageSize*(PageIndex+1)); ++I)
            {
                const FString Id=Page[I]->Id;
                Button(Choices,Page[I]->Label,Studio.ActiveDestination==Id,[this,Id]{GoTour(Id);});
            }
            if (Pages>1) Button(Choices,TEXT("הבא"),false,[this,Pages,PageIndex]{
                ActionPage=1+((PageIndex+1)%Pages); DrawInterface();
            });
        }
    }
    if (Panel==7 && Studio.SceneId==2)
    {
        for (int32 Floor=0; Floor<Studio.Floors.Num(); ++Floor)
        {
            const FString Label=Floor?FString::Printf(TEXT("%d"),Floor):FString(TEXT("קרקע"));
            Button(Choices,Label,ElevatorFloorPick==Floor,[this,Floor]{
                ElevatorFloorPick=Floor; RideElevator(Floor);
            });
        }
    }
    if (Panel==8 && Studio.SceneId==2)
    {
        Studio.bFurnitureEdit=true;
        for (int32 I=0; I<Studio.FurnitureCategories.Num(); ++I)
        {
            const FString Label=Studio.FurnitureCategoryLabels.IsValidIndex(I)
                ? Studio.FurnitureCategoryLabels[I] : Studio.FurnitureCategories[I];
            Button(Choices,Label,FurnitureCategory==I,[this,I]{FurnitureCategory=I;ActionPage=0;DrawInterface();});
        }
        Choices->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(10)];
        TArray<const FStudioFurnitureKind*> Page;
        const FString CatId=Studio.FurnitureCategories.IsValidIndex(FurnitureCategory)
            ? Studio.FurnitureCategories[FurnitureCategory] : FString();
        for (const FStudioFurnitureKind& Kind : Studio.FurnitureCatalog)
            if (Kind.Category==CatId) Page.Add(&Kind);
        const int32 PageSize=3;
        const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(Page.Num(),PageSize));
        ActionPage=FMath::Clamp(ActionPage,0,Pages-1);
        if (Pages>1) Button(Choices,TEXT("הקודם"),false,[this,Pages]{
            ActionPage=(ActionPage+Pages-1)%Pages; DrawInterface();
        });
        for (int32 I=PageSize*ActionPage; I<FMath::Min(Page.Num(),PageSize*(ActionPage+1)); ++I)
        {
            const FString KindId=Page[I]->Id;
            Button(Choices,Page[I]->Label,false,[this,KindId]{
                const FString Label=Studio.AddFurniture(this,KindId,Destination);
                ShowMessage(Label); DrawInterface();
            });
        }
        if (Pages>1) Button(Choices,TEXT("הבא"),false,[this,Pages]{
            ActionPage=(ActionPage+1)%Pages; DrawInterface();
        });
        if (SelectedFurniture!=INDEX_NONE)
        {
            Button(Choices,TEXT("מחק"),false,[this]{
                Studio.RemoveFurniture(SelectedFurniture); SelectedFurniture=INDEX_NONE;
                ShowMessage(TEXT("הפריט נמחק")); DrawInterface();
            });
            Button(Choices,TEXT("סובב"),false,[this]{
                if (Studio.Furniture.IsValidIndex(SelectedFurniture))
                {
                    FStudioFurnitureItem& Item=Studio.Furniture[SelectedFurniture];
                    Studio.MoveFurniture(SelectedFurniture,Item.Position,Item.YawDegrees+90.f);
                    DrawInterface();
                }
            });
        }
        Button(Choices,TEXT("שמירה"),false,[this]{
            Studio.SaveFurnitureLayout(Studio.FurnitureScopeKey());
            ShowMessage(TEXT("הפריסה נשמרה במכשיר")); DrawInterface();
        });
    }
    if (Panel) Stack->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,8)[Plate(Choices)];

    if (bShowMap && Studio.SceneId==2 && Studio.Floors.IsValidIndex(Studio.TourFloor))
    {
        const FStudioFloor& Floor=Studio.Floors[Studio.TourFloor];
        TSharedRef<SVerticalBox> Map=SNew(SVerticalBox);
        Map->AddSlot().AutoHeight().Padding(0,0,0,6)
            [Label(FString::Printf(TEXT("%s  •  %d בניינים במתחם"),*Floor.Label,Studio.District.Num()),Gold,15)];
        TSharedRef<SHorizontalBox> Units=SNew(SHorizontalBox);
        int32 Shown=0;
        for (const FStudioUnit& Unit : Floor.Units)
        {
            if (Shown>=8) break;
            Button(Units,FString::Printf(TEXT("%d"),Unit.Number),Studio.ActiveUnit==Unit.Number,
                [this,Dest=Unit.Destination]{GoTour(Dest);});
            ++Shown;
        }
        Map->AddSlot().AutoHeight()[Units];
        Map->AddSlot().AutoHeight().Padding(0,8,0,0)
            [Label(TEXT("מיקום נוכחי נשמר בסיור. בחרו דירה מהרשימה."),Pearl,13)];
        Screen->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(18,0,0,0)[Plate(Map)];
    }

    TSharedRef<SHorizontalBox> Tools=SNew(SHorizontalBox);
    auto Tab=[this,Tools](const TCHAR* Name,int32 Id){
        StudioUI::Button(Tools,Name,Panel==Id,[this,Id]{
            ActionPage=0;Panel=Panel==Id?0:Id;
            if (Panel!=8) Studio.bFurnitureEdit=false;
            Notice.Empty();DrawInterface();
        });
    };
    Tab(TEXT("מבטים"),1);
    if (Studio.SceneId==2) Tab(TEXT("סיור"),6);
    if (Studio.SceneId==0) Tab(TEXT("חומרים"),2);
    Tab(TEXT("תאורה"),3);
    if (!Studio.Actions.IsEmpty())
    {
        Tab(TEXT("פתיחה"),4);
        Button(Tools,TEXT("סגירת הכול"),false,[this]{Studio.CloseAll();ShowMessage(TEXT("סוגרים את כל החלקים"));DrawInterface();});
    }
    if (Studio.SceneId==2 && !Studio.FurnitureCatalog.IsEmpty()) Tab(TEXT("ריהוט"),8);
    Tab(TEXT("גרפיקה"),5);
    Stack->AddSlot().AutoHeight().HAlign(HAlign_Center)[Plate(Tools)];
    Screen->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(14,0,14,14)[Stack];
}
