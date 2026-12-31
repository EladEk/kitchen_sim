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
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Rendering/DrawElements.h"
#include "Misc/DateTime.h"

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

class SStudioFloorMap : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SStudioFloorMap) {}
        SLATE_ARGUMENT(TArray<TArray<FVector2D>>, Walls)
        SLATE_ARGUMENT(TArray<TArray<FVector2D>>, Units)
        SLATE_ARGUMENT(TArray<FLinearColor>, UnitColors)
        SLATE_ARGUMENT(TArray<TArray<FVector2D>>, Doors)
        SLATE_ARGUMENT(FVector2D, Pose)
        SLATE_ARGUMENT(FVector2D, Look)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs)
    {
        Walls = InArgs._Walls;
        Units = InArgs._Units;
        UnitColors = InArgs._UnitColors;
        Doors = InArgs._Doors;
        Pose = InArgs._Pose;
        Look = InArgs._Look;
        TArray<FVector2D> All;
        auto Collect = [&](const TArray<TArray<FVector2D>>& Rings)
        {
            for (const TArray<FVector2D>& Ring : Rings) All.Append(Ring);
        };
        Collect(Walls); Collect(Units); Collect(Doors);
        All.Add(Pose);
        Min = FVector2D(1e9,1e9); Max = FVector2D(-1e9,-1e9);
        for (const FVector2D& P : All)
        {
            Min.X = FMath::Min(Min.X, P.X); Min.Y = FMath::Min(Min.Y, P.Y);
            Max.X = FMath::Max(Max.X, P.X); Max.Y = FMath::Max(Max.Y, P.Y);
        }
        if (Max.X <= Min.X) { Min = FVector2D(-400,-400); Max = FVector2D(400,400); }
        Min -= FVector2D(40,40); Max += FVector2D(40,40);
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(280.f, 248.f); }

    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
    {
        const FVector2D Size = Geo.GetLocalSize();
        const float SpanX = FMath::Max(1.f, float(Max.X-Min.X));
        const float SpanY = FMath::Max(1.f, float(Max.Y-Min.Y));
        const float Scale = FMath::Min(Size.X/SpanX, Size.Y/SpanY);
        auto Map = [&](const FVector2D& P)
        {
            return FVector2D((P.X-Min.X)*Scale + (Size.X-SpanX*Scale)*.5f,
                Size.Y - ((P.Y-Min.Y)*Scale + (Size.Y-SpanY*Scale)*.5f));
        };
        auto DrawRing = [&](const TArray<FVector2D>& Ring, FLinearColor Colour, float Width)
        {
            if (Ring.Num() < 2) return;
            TArray<FVector2D> Points;
            for (const FVector2D& P : Ring) Points.Add(Map(P));
            Points.Add(Map(Ring[0]));
            FSlateDrawElement::MakeLines(Out, Layer, Geo.ToPaintGeometry(), Points,
                ESlateDrawEffect::None, Colour, true, Width);
        };
        for (const TArray<FVector2D>& Wall : Walls) DrawRing(Wall, FLinearColor(.86f,.82f,.7f,.95f), 1.4f);
        for (int32 I=0; I<Units.Num(); ++I)
            DrawRing(Units[I], UnitColors.IsValidIndex(I) ? UnitColors[I] : FLinearColor(.35f,.55f,.5f,.8f), 1.2f);
        for (const TArray<FVector2D>& Door : Doors) DrawRing(Door, FLinearColor(.92f,.64f,.32f,1.f), 2.f);
        const FVector2D Eye = Map(Pose), Ahead = Map(Pose + Look * 80.f);
        TArray<FVector2D> Heading = {Eye, Ahead};
        FSlateDrawElement::MakeLines(Out, Layer+1, Geo.ToPaintGeometry(), Heading,
            ESlateDrawEffect::None, FLinearColor(.2f,.85f,.7f,1.f), true, 2.4f);
        TArray<FVector2D> Mark = {Eye + FVector2D(-4,-4), Eye + FVector2D(4,4)};
        FSlateDrawElement::MakeLines(Out, Layer+1, Geo.ToPaintGeometry(), Mark,
            ESlateDrawEffect::None, FLinearColor(.95f,.95f,.9f,1.f), true, 3.f);
        return Layer+2;
    }

private:
    TArray<TArray<FVector2D>> Walls, Units, Doors;
    TArray<FLinearColor> UnitColors;
    FVector2D Pose = FVector2D::ZeroVector, Look = FVector2D(0,1);
    FVector2D Min = FVector2D::ZeroVector, Max = FVector2D::ZeroVector;
};

class SStudioKitchenSheet : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SStudioKitchenSheet) {}
        SLATE_ARGUMENT(int32, Mode)
        SLATE_ARGUMENT(TArray<FStudioSheetUnit>, Long)
        SLATE_ARGUMENT(TArray<FStudioSheetUnit>, Short)
        SLATE_ARGUMENT(TArray<FStudioSheetUnit>, Uppers)
        SLATE_ARGUMENT(TArray<FStudioSheetUnit>, IslandUnits)
        SLATE_ARGUMENT(float, RoomLong)
        SLATE_ARGUMENT(float, RoomShort)
        SLATE_ARGUMENT(float, RoomHeight)
        SLATE_ARGUMENT(float, IslandX)
        SLATE_ARGUMENT(float, IslandZ)
        SLATE_ARGUMENT(float, IslandW)
        SLATE_ARGUMENT(float, IslandD)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs)
    {
        Mode = InArgs._Mode;
        Long = InArgs._Long; Short = InArgs._Short; Uppers = InArgs._Uppers; IslandUnits = InArgs._IslandUnits;
        RoomLong = InArgs._RoomLong; RoomShort = InArgs._RoomShort; RoomHeight = InArgs._RoomHeight;
        IslandX = InArgs._IslandX; IslandZ = InArgs._IslandZ; IslandW = InArgs._IslandW; IslandD = InArgs._IslandD;
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(340.f, 260.f); }

    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
    {
        const FVector2D Size = Geo.GetLocalSize();
        auto Box = [&](float X, float Y, float W, float H, FLinearColor Colour)
        {
            TArray<FVector2D> Ring = {FVector2D(X,Y), FVector2D(X+W,Y), FVector2D(X+W,Y+H), FVector2D(X,Y+H), FVector2D(X,Y)};
            FSlateDrawElement::MakeLines(Out, Layer, Geo.ToPaintGeometry(), Ring, ESlateDrawEffect::None, Colour, true, 1.4f);
        };
        if (Mode == 0)
        {
            const float Scale = FMath::Min((Size.X-16.f)/FMath::Max(1.f,RoomLong), (Size.Y-16.f)/FMath::Max(1.f,RoomShort));
            auto MapX = [&](float Mm){ return 8.f + Mm * Scale; };
            auto MapY = [&](float Mm){ return 8.f + Mm * Scale; };
            Box(MapX(0), MapY(0), RoomLong*Scale, RoomShort*Scale, FLinearColor(.86f,.82f,.7f,1.f));
            for (const FStudioSheetUnit& M : Long) Box(MapX(M.X), MapY(0), M.W*Scale, M.D*Scale, FLinearColor(.72f,.68f,.58f,1.f));
            for (const FStudioSheetUnit& M : Short) Box(MapX(0), MapY(M.Z), M.D*Scale, M.W*Scale, FLinearColor(.62f,.70f,.66f,1.f));
            Box(MapX(IslandX), MapY(IslandZ), IslandW*Scale, IslandD*Scale, FLinearColor(.92f,.64f,.32f,1.f));
            for (const FStudioSheetUnit& M : IslandUnits) Box(MapX(M.X), MapY(IslandZ+20), M.W*Scale, 80.f*Scale, FLinearColor(.8f,.75f,.62f,1.f));
        }
        else
        {
            const bool bLong = Mode == 1;
            const float Width = bLong ? RoomLong : RoomShort;
            const float Scale = FMath::Min((Size.X-16.f)/FMath::Max(1.f,Width), (Size.Y-16.f)/FMath::Max(1.f,RoomHeight));
            auto MapX = [&](float Mm){ return 8.f + Mm * Scale; };
            auto MapY = [&](float Mm){ return Size.Y - 8.f - Mm * Scale; };
            Box(MapX(0), MapY(RoomHeight), Width*Scale, RoomHeight*Scale, FLinearColor(.86f,.82f,.7f,1.f));
            const TArray<FStudioSheetUnit>& Units = bLong ? Long : Short;
            for (const FStudioSheetUnit& M : Units)
            {
                const float X = bLong ? M.X : RoomShort - M.Z - M.W;
                Box(MapX(X), MapY(M.H), M.W*Scale, M.H*Scale, FLinearColor(.72f,.68f,.58f,1.f));
            }
            if (bLong) for (const FStudioSheetUnit& M : Uppers)
                Box(MapX(M.X), MapY(M.H + 1500.f), M.W*Scale, M.H*Scale, FLinearColor(.62f,.70f,.66f,1.f));
        }
        return Layer+1;
    }

private:
    int32 Mode = 0;
    TArray<FStudioSheetUnit> Long, Short, Uppers, IslandUnits;
    float RoomLong = 5550, RoomShort = 3336, RoomHeight = 2700;
    float IslandX = 0, IslandZ = 0, IslandW = 2440, IslandD = 900;
};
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
        if (Studio.SceneId!=2)
        {
            Button(Choices,TEXT("יום −"),false,[this]{
                Studio.SolarMinutes=FMath::Clamp(Studio.SolarMinutes-30,0,1410); Lighting=0; Illuminate(); DrawInterface();
            });
            Choices->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6,0)
                [Label(FString::Printf(TEXT("%s  %02d:%02d"),*Studio.SolarDate,Studio.SolarMinutes/60,Studio.SolarMinutes%60),Gold,14)];
            Button(Choices,TEXT("יום +"),false,[this]{
                Studio.SolarMinutes=FMath::Clamp(Studio.SolarMinutes+30,0,1410); Lighting=0; Illuminate(); DrawInterface();
            });
            Button(Choices,TEXT("תאריך −"),false,[this]{
                FDateTime Date;
                if (FDateTime::ParseIso8601(*(Studio.SolarDate+TEXT("T12:00:00Z")), Date))
                    Studio.SolarDate=(Date-FTimespan::FromDays(1)).ToIso8601().Left(10);
                Lighting=0; Illuminate(); DrawInterface();
            });
            Button(Choices,TEXT("תאריך +"),false,[this]{
                FDateTime Date;
                if (FDateTime::ParseIso8601(*(Studio.SolarDate+TEXT("T12:00:00Z")), Date))
                    Studio.SolarDate=(Date+FTimespan::FromDays(1)).ToIso8601().Left(10);
                Lighting=0; Illuminate(); DrawInterface();
            });
        }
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
        // Compact floor pager (phones cannot fit nine floor chips on one row),
        // then the apartments on that floor, plus a one-tap return to unit 4.
        const FString HomeDest = Studio.DefaultDestination.IsEmpty()
            ? FString(TEXT("unit:4:0")) : Studio.DefaultDestination;
        Button(Choices,TEXT("דירה 4"),Studio.ActiveDestination==HomeDest,[this,HomeDest]{
            GoTour(HomeDest); bShowMap=true;
        });
        Choices->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(8)];
        const int32 FloorCount=Studio.Floors.Num();
        const int32 FloorPageSize=4;
        const int32 FloorPages=FMath::Max(1,FMath::DivideAndRoundUp(FloorCount,FloorPageSize));
        const int32 FirstFloor=FMath::Clamp((Studio.TourFloor/FloorPageSize)*FloorPageSize,0,FMath::Max(0,FloorCount-1));
        if (FloorPages>1) Button(Choices,TEXT("קומות −"),false,[this,FloorPageSize]{
            Studio.SetTourFloor(FMath::Max(0,Studio.TourFloor-FloorPageSize));
            ActionPage=1; DrawInterface();
        });
        for (int32 I=FirstFloor; I<FMath::Min(FloorCount,FirstFloor+FloorPageSize); ++I)
        {
            const FStudioFloor& Floor=Studio.Floors[I];
            Button(Choices,Floor.Label,Studio.TourFloor==Floor.Level,[this,Level=Floor.Level]{
                Studio.SetTourFloor(Level); ActionPage=1; DrawInterface();
            });
        }
        if (FloorPages>1) Button(Choices,TEXT("קומות +"),false,[this,FloorPageSize,FloorCount]{
            Studio.SetTourFloor(FMath::Min(FloorCount-1,Studio.TourFloor+FloorPageSize));
            ActionPage=1; DrawInterface();
        });
        Choices->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(10)];
        TArray<const FStudioDestination*> Page;
        for (const FStudioDestination& Dest : Studio.Destinations)
            if (Dest.Floor==Studio.TourFloor && Dest.Unit>0) Page.Add(&Dest);
        const int32 PageSize=4;
        const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(Page.Num(),PageSize));
        if (ActionPage<1) ActionPage=1;
        const int32 PageIndex=FMath::Clamp(ActionPage-1,0,Pages-1);
        if (Pages>1) Button(Choices,TEXT("הקודם"),false,[this,Pages,PageIndex]{
            ActionPage=1+((PageIndex+Pages-1)%Pages); DrawInterface();
        });
        for (int32 I=PageSize*PageIndex; I<FMath::Min(Page.Num(),PageSize*(PageIndex+1)); ++I)
        {
            const FString Id=Page[I]->Id;
            Button(Choices,Page[I]->Label,Studio.ActiveDestination==Id,[this,Id]{
                GoTour(Id); bShowMap=true;
            });
        }
        if (Pages>1) Button(Choices,TEXT("הבא"),false,[this,Pages,PageIndex]{
            ActionPage=1+((PageIndex+1)%Pages); DrawInterface();
        });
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
                    ShowMessage(Studio.PlacementHint(SelectedFurniture));
                    DrawInterface();
                }
            });
            Button(Choices,TEXT("שכפול"),false,[this]{
                Studio.DuplicateFurniture(SelectedFurniture);
                SelectedFurniture=Studio.Furniture.Num()-1;
                ShowMessage(TEXT("הפריט שוכפל")); DrawInterface();
            });
            Button(Choices,TEXT("רחב+"),false,[this]{Studio.ResizeFurniture(SelectedFurniture,10,0,0);DrawInterface();});
            Button(Choices,TEXT("עומק+"),false,[this]{Studio.ResizeFurniture(SelectedFurniture,0,10,0);DrawInterface();});
            Button(Choices,TEXT("הזז"),false,[this]{
                if (Studio.Furniture.IsValidIndex(SelectedFurniture))
                {
                    FStudioFurnitureItem& Item=Studio.Furniture[SelectedFurniture];
                    Studio.PushHistory();
                    Studio.MoveFurniture(SelectedFurniture,Item.Position+FVector(20,0,0),Item.YawDegrees,false);
                    ShowMessage(Studio.PlacementHint(SelectedFurniture));
                    DrawInterface();
                }
            });
        }
        Button(Choices,Studio.bFurnitureSnap?TEXT("הצמדה"):TEXT("חופשי"),Studio.bFurnitureSnap,[this]{
            Studio.bFurnitureSnap=!Studio.bFurnitureSnap; DrawInterface();
        });
        Button(Choices,TEXT("בטל"),false,[this]{
            ShowMessage(Studio.UndoFurniture()?TEXT("בוטל"):TEXT("אין פעולה לביטול")); DrawInterface();
        });
        Button(Choices,TEXT("שחזר"),false,[this]{
            ShowMessage(Studio.RedoFurniture()?TEXT("שוחזר"):TEXT("אין פעולה לשחזור")); DrawInterface();
        });
        Button(Choices,TEXT("שמירה"),false,[this]{
            Studio.SaveFurnitureLayout(Studio.FurnitureScopeKey());
            ShowMessage(TEXT("הפריסה נשמרה במכשיר")); DrawInterface();
        });
        Button(Choices,TEXT("מדף"),false,[this]{
            const FString Title=FString::Printf(TEXT("פריסה %d"),Studio.SavedLayouts.Num()+1);
            ShowMessage(Studio.SaveNamedLayout(Title)?TEXT("הפריסה נשמרה במדף"):TEXT("לא ניתן לשמור"));
            DrawInterface();
        });
        for (int32 I=0; I<Studio.SavedLayouts.Num(); ++I)
        {
            const FString Title=Studio.SavedLayouts[I].Title;
            Button(Choices,Title,false,[this,I]{
                ShowMessage(Studio.LoadNamedLayout(I)?TEXT("הפריסה נטענה"):TEXT("הפריסה חסרה"));
                DrawInterface();
            });
        }
        Button(Choices,TEXT("ייצוא"),false,[this]{
            ShowMessage(Studio.ExportLayoutFile()?TEXT("הקובץ נשמר ב־Saved/Studio"):TEXT("הייצוא נכשל"));
        });
        Button(Choices,TEXT("ייבוא"),false,[this]{
            ShowMessage(Studio.ImportLayoutFile()?TEXT("הפריסה יובאה"):TEXT("אין קובץ לייבוא"));
            DrawInterface();
        });
    }
    if (Panel==9 && Studio.SceneId==1)
    {
        for (int32 I=0; I<Studio.WallFinishes.Num(); ++I)
            Button(Choices,Studio.WallFinishes[I].Label,Studio.WallFinish==I,[this,I]{
                Studio.WallFinish=I; Studio.ApplyHomeFinishes(); Illuminate(); DrawInterface();
            },Studio.WallFinishes[I].Tint);
        Choices->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(10)];
        for (int32 I=0; I<Studio.FloorFinishes.Num(); ++I)
            Button(Choices,Studio.FloorFinishes[I].Label,Studio.FloorFinish==I,[this,I]{
                Studio.FloorFinish=I; Studio.ApplyHomeFinishes(); Illuminate(); DrawInterface();
            },Studio.FloorFinishes[I].Tint);
    }
    if (Panel==10)
    {
        Button(Choices,TEXT("חשמל"),Studio.bElectrical,[this]{Studio.bElectrical=!Studio.bElectrical;Studio.SetOverlayVisible();DrawInterface();});
        Button(Choices,TEXT("מים"),Studio.bWater,[this]{Studio.bWater=!Studio.bWater;Studio.SetOverlayVisible();DrawInterface();});
        Button(Choices,TEXT("תאורה"),Studio.bLighting,[this]{Studio.bLighting=!Studio.bLighting;Studio.SetOverlayVisible();DrawInterface();});
        Button(Choices,TEXT("קבלן"),Studio.bMep,[this]{Studio.bMep=!Studio.bMep;Studio.SetOverlayVisible();DrawInterface();});
        Button(Choices,TEXT("דוח"),bShowReport,[this]{bShowReport=!bShowReport;DrawInterface();});
        Button(Choices,TEXT("צילום"),false,[this]{ShowMessage(TEXT("הצילום נשמר: ")+Studio.CapturePhoto());});
        Button(Choices,TEXT("שמור גרסה"),false,[this]{
            const FString Title=FString::Printf(TEXT("גרסה %d"),Studio.PersonalVariants.Num()+1);
            ShowMessage(Studio.SavePersonalVariant(Title)?TEXT("הגרסה נשמרה"):TEXT("לא ניתן לשמור"));
            DrawInterface();
        });
        for (int32 I=0; I<Studio.PersonalVariants.Num(); ++I)
        {
            Button(Choices,Studio.PersonalVariants[I].Title,false,[this,I]{
                if (Studio.LoadPersonalVariant(I)) { Illuminate(); ShowMessage(TEXT("הגרסה נטענה")); }
                DrawInterface();
            });
        }
    }
    if (Panel==11 && Studio.SceneId==1)
    {
        Button(Choices,TEXT("מחסן"),Studio.SelectedYard==TEXT("shed"),[this]{Studio.SelectedYard=TEXT("shed");DrawInterface();});
        Button(Choices,TEXT("פרגולה"),Studio.SelectedYard==TEXT("pergola"),[this]{Studio.SelectedYard=TEXT("pergola");DrawInterface();});
        Button(Choices,TEXT("גדר"),Studio.SelectedYard==TEXT("fence"),[this]{Studio.SelectedYard=TEXT("fence");DrawInterface();});
        if (Studio.SelectedYard!=TEXT("fence"))
        {
            Button(Choices,TEXT("שמאלה"),false,[this]{ShowMessage(Studio.ChangeYard(Studio.SelectedYard,-.1f,0,0,0,0));DrawInterface();});
            Button(Choices,TEXT("ימינה"),false,[this]{ShowMessage(Studio.ChangeYard(Studio.SelectedYard,.1f,0,0,0,0));DrawInterface();});
            Button(Choices,TEXT("למעלה"),false,[this]{ShowMessage(Studio.ChangeYard(Studio.SelectedYard,0,-.1f,0,0,0));DrawInterface();});
            Button(Choices,TEXT("למטה"),false,[this]{ShowMessage(Studio.ChangeYard(Studio.SelectedYard,0,.1f,0,0,0));DrawInterface();});
            Button(Choices,TEXT("רוחב+"),false,[this]{ShowMessage(Studio.ChangeYard(Studio.SelectedYard,0,0,.1f,0,0));DrawInterface();});
            Button(Choices,TEXT("עומק+"),false,[this]{ShowMessage(Studio.ChangeYard(Studio.SelectedYard,0,0,0,.1f,0));DrawInterface();});
        }
        Button(Choices,TEXT("גובה+"),false,[this]{ShowMessage(Studio.ChangeYard(Studio.SelectedYard,0,0,0,0,.1f));DrawInterface();});
        Button(Choices,TEXT("גובה−"),false,[this]{ShowMessage(Studio.ChangeYard(Studio.SelectedYard,0,0,0,0,-.1f));DrawInterface();});
        Button(Choices,TEXT("מקורי"),false,[this]{Studio.ResetYard(Studio.SelectedYard);ShowMessage(Studio.YardStatus());DrawInterface();});
    }
    if (Panel==12 && Studio.SceneId==1)
    {
        for (const FStudioCamera& Cam : Studio.Cameras)
            Button(Choices,Cam.Id,Studio.SelectedCamera==Cam.Id,[this,Id=Cam.Id]{Studio.SelectedCamera=Id;DrawInterface();});
        Button(Choices,TEXT("הזזה−"),false,[this]{Studio.NudgeCamera(-.04f,0,0,0);DrawInterface();});
        Button(Choices,TEXT("הזזה+"),false,[this]{Studio.NudgeCamera(.04f,0,0,0);DrawInterface();});
        Button(Choices,TEXT("סיבוב−"),false,[this]{Studio.NudgeCamera(0,-5.f,0,0);DrawInterface();});
        Button(Choices,TEXT("סיבוב+"),false,[this]{Studio.NudgeCamera(0,5.f,0,0);DrawInterface();});
        Button(Choices,TEXT("הטיה−"),false,[this]{Studio.NudgeCamera(0,0,-2.f,0);DrawInterface();});
        Button(Choices,TEXT("הטיה+"),false,[this]{Studio.NudgeCamera(0,0,2.f,0);DrawInterface();});
        Button(Choices,TEXT("גובה+"),false,[this]{Studio.NudgeCamera(0,0,0,.02f);DrawInterface();});
        Button(Choices,TEXT("מבט מצלמה"),false,[this]{
            FVector Eye,Look;
            if (Studio.CameraView(Eye,Look))
            {
                bWalk=false; Destination=Look; Aim=(Look-Eye).Rotation(); Zoom=FVector::Dist(Look,Eye);
                Pivot=Destination; Angle=Aim; Range=Zoom; MoveCamera(0);
                ShowMessage(TEXT("מבט ממצלמת האבטחה"));
            }
            DrawInterface();
        });
        Button(Choices,TEXT("מקורי"),false,[this]{Studio.ResetCameras();DrawInterface();});
        Studio.SetCamerasVisible(true);
    }
    if (Panel==13 && Studio.SceneId==0)
    {
        Button(Choices,TEXT("תוכנית"),Studio.KitchenSheet==0,[this]{Studio.KitchenSheet=0;DrawInterface();});
        Button(Choices,TEXT("קיר עבודה"),Studio.KitchenSheet==1,[this]{Studio.KitchenSheet=1;DrawInterface();});
        Button(Choices,TEXT("קיר מקרר"),Studio.KitchenSheet==2,[this]{Studio.KitchenSheet=2;DrawInterface();});
    }
    if (Panel) Stack->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,8)[Plate(Choices)];

    if (bShowMap && Studio.SceneId==2 && Studio.Floors.IsValidIndex(Studio.TourFloor))
    {
        const FStudioFloor& Floor=Studio.Floors[Studio.TourFloor];
        TSharedRef<SVerticalBox> Map=SNew(SVerticalBox);
        Map->AddSlot().AutoHeight().Padding(0,0,0,6)
            [Label(FString::Printf(TEXT("%s  •  %d בניינים במתחם"),*Floor.Label,Studio.District.Num()),Gold,15)];
        TArray<TArray<FVector2D>> UnitPolys, DoorPolys;
        TArray<FLinearColor> UnitColors;
        for (const FStudioUnit& Unit : Floor.Units)
        {
            UnitPolys.Add(Unit.Polygon.Num()>=3 ? Unit.Polygon : TArray<FVector2D>{
                FVector2D(Unit.Bounds.X,Unit.Bounds.Y), FVector2D(Unit.Bounds.Z,Unit.Bounds.Y),
                FVector2D(Unit.Bounds.Z,Unit.Bounds.W), FVector2D(Unit.Bounds.X,Unit.Bounds.W)});
            UnitColors.Add(Studio.ActiveUnit==Unit.Number ? FLinearColor(.2f,.75f,.62f,1.f) : FLinearColor(.35f,.55f,.5f,.75f));
        }
        for (const FStudioMapDoor& Door : Floor.Map.Doors)
        {
            const int32* Slot = Studio.ActionIds.Find(TEXT("door:")+Door.Id);
            const bool bOpen = Slot && Studio.Actions.IsValidIndex(*Slot) ? Studio.Actions[*Slot].bOpen : Door.bDefaultOpen;
            DoorPolys.Add(bOpen ? Door.Open : Door.Closed);
        }
        Map->AddSlot().AutoHeight().Padding(0,0,0,8)
            [SNew(SBox).WidthOverride(280.f).HeightOverride(248.f)
                [SNew(StudioUI::SStudioFloorMap)
                    .Walls(Floor.Map.Walls)
                    .Units(UnitPolys)
                    .UnitColors(UnitColors)
                    .Doors(DoorPolys)
                    .Pose(FVector2D(Destination.X,Destination.Y))
                    .Look(FVector2D(Aim.Vector().X,Aim.Vector().Y))]];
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
            [Label(TEXT("הנקודה מסמנת את המיקום. דלתות זהב פתוחות או סגורות."),Pearl,13)];
        Screen->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(18,0,0,0)[Plate(Map)];
    }

    if (Panel==11 && Studio.SceneId==1)
    {
        Screen->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(18,0,0,0)
            [Plate(Label(Studio.YardError.IsEmpty()?Studio.YardStatus():Studio.YardError, Pearl, 14))];
    }
    if (Panel==12 && Studio.SceneId==1)
    {
        Screen->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0,0,18,0)
            [Plate(SNew(SBox).WidthOverride(320.f)
                [SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(Pearl)
                    .Font(StudioUI::UiFont(FName("Regular"),13))
                    .TextShapingMethod(ETextShapingMethod::FullShaping)
                    .FlowDirectionPreference(EFlowDirectionPreference::Culture)
                    .Text(FText::FromString(Studio.AssessCameras()))])];
    }
    if (Panel==13 && Studio.SceneId==0)
    {
        const TCHAR* Titles[]={TEXT("תוכנית ארונות"),TEXT("קיר העבודה"),TEXT("קיר המקרר")};
        TSharedRef<SVerticalBox> Sheet=SNew(SVerticalBox);
        Sheet->AddSlot().AutoHeight().Padding(0,0,0,6)[Label(Titles[FMath::Clamp(Studio.KitchenSheet,0,2)],Gold,15)];
        Sheet->AddSlot().AutoHeight()
            [SNew(SBox).WidthOverride(340.f).HeightOverride(260.f)
                [SNew(StudioUI::SStudioKitchenSheet)
                    .Mode(Studio.KitchenSheet)
                    .Long(Studio.SheetLong)
                    .Short(Studio.SheetShort)
                    .Uppers(Studio.SheetUppers)
                    .IslandUnits(Studio.SheetIsland)
                    .RoomLong(Studio.SheetLongMm)
                    .RoomShort(Studio.SheetShortMm)
                    .RoomHeight(Studio.SheetHeightMm)
                    .IslandX(Studio.SheetIslandX)
                    .IslandZ(Studio.SheetIslandZ)
                    .IslandW(Studio.SheetIslandW)
                    .IslandD(Studio.SheetIslandD)]];
        Sheet->AddSlot().AutoHeight().Padding(0,8,0,0)
            [Label(FString::Printf(TEXT("%d × %d מ״מ"), FMath::RoundToInt(Studio.SheetLongMm), FMath::RoundToInt(Studio.SheetShortMm)),Pearl,13)];
        Screen->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(18,0,0,0)[Plate(Sheet)];
    }

    if (bShowReport)
    {
        Screen->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0,0,18,0)
            [Plate(SNew(SBox).WidthOverride(320.f)
                [SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(Pearl)
                    .Font(StudioUI::UiFont(FName("Regular"),14))
                    .TextShapingMethod(ETextShapingMethod::FullShaping)
                    .FlowDirectionPreference(EFlowDirectionPreference::Culture)
                    .Text(FText::FromString(Studio.PlanningReport()))])];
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
    if (Studio.SceneId==2)
    {
        // סיור must enter the walk tour immediately. Opening only a floor chip
        // row was unusable on phones; default destination is Elad's apartment 4.
        StudioUI::Button(Tools,TEXT("סיור"),bWalk || Panel==6,[this]{
            if (bWalk)
            {
                ActionPage=1; Panel=Panel==6?0:6;
                if (Panel!=8) Studio.bFurnitureEdit=false;
                Notice.Empty(); DrawInterface();
                return;
            }
            const FString Dest = Studio.DefaultDestination.IsEmpty()
                ? FString(TEXT("unit:4:0")) : Studio.DefaultDestination;
            GoTour(Dest);
            bShowMap=true;
            ShowMessage(TEXT("צד שמאל לתנועה  •  צד ימין למבט  •  מפה ומעלית למעלה"));
        });
    }
    if (Studio.SceneId==0) Tab(TEXT("חומרים"),2);
    if (Studio.SceneId==1) Tab(TEXT("גימורים"),9);
    if (Studio.SceneId==1) Tab(TEXT("חצר"),11);
    if (Studio.SceneId==1) Tab(TEXT("מצלמות"),12);
    if (Studio.SceneId==0) Tab(TEXT("תוכנית"),13);
    if (Studio.SceneId!=2) Tab(TEXT("שירות"),10);
    Tab(TEXT("תאורה"),3);
    if (!Studio.Actions.IsEmpty())
    {
        Tab(Studio.SceneId==2?TEXT("דלתות"):TEXT("פתיחה"),4);
        Button(Tools,Studio.SceneId==2?TEXT("דלתות פתוחות"):TEXT("סגירת הכול"),false,[this]{
            if (Studio.SceneId==2) { Studio.OpenDefaultDoors(); ShowMessage(TEXT("הדלתות נפתחות")); }
            else { Studio.CloseAll(); ShowMessage(TEXT("סוגרים את כל החלקים")); }
            DrawInterface();
        });
    }
    if (Studio.SceneId==2 && !Studio.FurnitureCatalog.IsEmpty()) Tab(TEXT("ריהוט"),8);
    Tab(TEXT("גרפיקה"),5);
    Stack->AddSlot().AutoHeight().HAlign(HAlign_Center)[Plate(Tools)];
    Screen->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(14,0,14,14)[Stack];
}
