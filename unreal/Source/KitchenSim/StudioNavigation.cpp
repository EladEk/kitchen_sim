#include "StudioPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerController.h"

void AStudioPawn::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindTouch(IE_Pressed,this,&AStudioPawn::TouchDown);
    Input->BindTouch(IE_Repeat,this,&AStudioPawn::TouchDrag);
    Input->BindTouch(IE_Released,this,&AStudioPawn::TouchUp);
    Input->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&AStudioPawn::MouseDown);
    Input->BindKey(EKeys::LeftMouseButton,IE_Released,this,&AStudioPawn::MouseUp);
    Input->BindKey(EKeys::MouseScrollUp,IE_Pressed,this,&AStudioPawn::ZoomIn);
    Input->BindKey(EKeys::MouseScrollDown,IE_Pressed,this,&AStudioPawn::ZoomOut);
    Input->BindKey(EKeys::Android_Back,IE_Pressed,this,&AStudioPawn::Back);
    Input->BindKey(EKeys::BackSpace,IE_Pressed,this,&AStudioPawn::Back);
}

void AStudioPawn::TakeView(int32 Index, bool bSnap)
{
    if (!Studio.Views.IsValidIndex(Index)) return;
    ActiveView = Index;
    const FStudioView& V = Studio.Views[Index];
    const bool bTourStart = Studio.SceneId==2 && (V.bWalk || !V.Destination.IsEmpty());
    if (bTourStart && !V.Destination.IsEmpty())
    {
        GoTour(V.Destination);
        return;
    }
    bWalk = (Studio.SceneId==1 && Index!=0) || (Studio.SceneId==2 && V.bWalk);
    Studio.bTourWalk = bWalk && Studio.SceneId==2;
    if (Studio.SceneId==2) Studio.RefreshFloorVisibility();
    Destination = bWalk ? V.Eye : V.Look;
    Aim = (V.Look-V.Eye).Rotation();
    Zoom = bWalk ? 0. : FVector::Dist(V.Look,V.Eye);
    Travel = FVector2D::ZeroVector;
    if (bSnap || bWalk)
    {
        Pivot=Destination; Angle=Aim; Range=Zoom;
        MoveCamera(0);
    }
}

void AStudioPawn::MoveCamera(float Dt)
{
    if (bWalk && !Travel.IsNearlyZero())
    {
        const FRotator Flat(0,Aim.Yaw,0);
        const FVector Step = Flat.RotateVector(FVector(Travel.Y,Travel.X,0))*FMath::Min(.075f,Dt)*145.;
        Destination = Studio.Walk(Destination,Step);
    }
    Pivot = bWalk ? Destination : FMath::VInterpTo(Pivot,Destination,Dt,8.f);
    Angle = FMath::RInterpTo(Angle,Aim,Dt,10.f);
    Range = FMath::Lerp(Range,Zoom,1.-FMath::Exp(-10.*Dt));
    Lens->SetRelativeLocationAndRotation(Pivot-Angle.Vector()*Range,Angle);
}

void AStudioPawn::TouchDown(ETouchIndex::Type Which,FVector Position)
{
    const int32 I=int32(Which);
    if (I>1 || !bReady) return;
    bPressed[I]=true;
    Finger[I]=FVector2D(Position.X,Position.Y);
    if (I==0) { StartPoint=Finger[0]; bDragged=false; }
    // Touches that begin on the Slate chrome must not become orbit/stick drags.
    if (I==0)
    {
        APlayerController* SizePC=Cast<APlayerController>(GetController());
        int32 Width=0,Height=0;
        if (SizePC) SizePC->GetViewportSize(Width,Height);
        if (Height>0 && (Position.Y<Height*.16f || Position.Y>Height*.78f))
            bPressed[0]=false;
    }
    if (bPressed[0] && bPressed[1]) { bDragged=true; Travel=FVector2D::ZeroVector; bFurnitureDrag=false; }
    if (I==0 && Studio.bFurnitureEdit)
    {
        APlayerController* PC=Cast<APlayerController>(GetController());
        FVector Origin,Direction;
        if (PC && PC->DeprojectScreenPositionToWorld(Position.X,Position.Y,Origin,Direction))
        {
            const int32 FurnitureId=Studio.PickFurniture(Origin,Direction);
            if (FurnitureId!=INDEX_NONE)
            {
                SelectedFurniture=FurnitureId;
                bFurnitureDrag=true;
                Studio.PushHistory();
            }
        }
    }
}

void AStudioPawn::TouchDrag(ETouchIndex::Type Which,FVector Position)
{
    const int32 I=int32(Which);
    if (I>1 || !bPressed[I] || !bReady) return;
    const FVector2D P(Position.X,Position.Y),D=P-Finger[I];
    const APlayerController* PC=Cast<APlayerController>(GetController());
    int32 Width=0,Height=0;
    if (PC) PC->GetViewportSize(Width,Height);
    const double Scale=1./FMath::Max(360,Height);
    if (bFurnitureDrag && Studio.bFurnitureEdit && Studio.Furniture.IsValidIndex(SelectedFurniture))
    {
        APlayerController* DragPC=Cast<APlayerController>(GetController());
        FVector Origin,Direction;
        if (DragPC && DragPC->DeprojectScreenPositionToWorld(P.X,P.Y,Origin,Direction) && FMath::Abs(Direction.Z)>0.02)
        {
            const float PlaneZ = bWalk ? Destination.Z - Studio.EyeHeightCm : 0.f;
            const float HitT = (PlaneZ - Origin.Z) / Direction.Z;
            if (HitT > 0)
            {
                const FVector Hit = Origin + Direction * HitT;
                FStudioFurnitureItem& Item = Studio.Furniture[SelectedFurniture];
                Studio.MoveFurniture(SelectedFurniture, Hit, Item.YawDegrees, false);
            }
        }
    }
    else if (bPressed[0] && bPressed[1])
    {
        const double Before=FVector2D::Distance(Finger[I],Finger[1-I]);
        const double After=FVector2D::Distance(P,Finger[1-I]);
        if (!bWalk && After>5 && Before>5)
        {
            Zoom=FMath::Clamp(Zoom*Before/After,38.,Studio.SceneId==2?22000.:3700.);
            Destination+=Aim.RotateVector(FVector(0,-D.X,D.Y))*Scale*Zoom*.42;
        }
    }
    else if (I==0)
    {
        if (FVector2D::Distance(P,StartPoint)*Scale>.012) bDragged=true;
        if (bDragged && bWalk && StartPoint.X<Width*.42)
        {
            const FVector2D Offset=P-StartPoint;
            Travel=(FVector2D(Offset.X,-Offset.Y)*Scale*5.).GetClampedToMaxSize(1.);
        }
        else if (bDragged)
        {
            Aim.Yaw+=D.X*Scale*(bWalk ? 130. : -130.);
            Aim.Pitch=FMath::Clamp(Aim.Pitch-D.Y*Scale*93.,-89.,bWalk?82.:18.);
        }
    }
    Finger[I]=P;
}

void AStudioPawn::TouchUp(ETouchIndex::Type Which,FVector Position)
{
    const int32 I=int32(Which);
    if (I>1 || !bPressed[I]) return;
    bPressed[I]=false;
    Travel=FVector2D::ZeroVector;
    if (I==0 && bFurnitureDrag)
    {
        bFurnitureDrag=false;
        if (Studio.Furniture.IsValidIndex(SelectedFurniture))
            ShowMessage(Studio.PlacementHint(SelectedFurniture).IsEmpty()
                ? Studio.Furniture[SelectedFurniture].Kind
                : Studio.PlacementHint(SelectedFurniture));
        DrawInterface();
        return;
    }
    if (I!=0 || !bReady || bDragged || bPressed[1]) return;
    if (bClean) { bClean=false; DrawInterface(); return; }
    APlayerController* PC=Cast<APlayerController>(GetController());
    FVector Origin,Direction;
    if (PC && PC->DeprojectScreenPositionToWorld(Position.X,Position.Y,Origin,Direction))
    {
        if (Studio.bFurnitureEdit && SelectedFurniture!=INDEX_NONE && FMath::Abs(Direction.Z)>0.02)
        {
            const float PlaneZ = bWalk ? Destination.Z - Studio.EyeHeightCm : 0.f;
            const float HitT = (PlaneZ - Origin.Z) / Direction.Z;
            if (HitT > 0)
            {
                Studio.MoveFurniture(SelectedFurniture, Origin+Direction*HitT,
                    Studio.Furniture[SelectedFurniture].YawDegrees);
                ShowMessage(Studio.PlacementHint(SelectedFurniture));
                DrawInterface();
                return;
            }
        }
        const int32 Id=Studio.Pick(Origin,Direction);
        if (Id!=INDEX_NONE) { ShowMessage(Studio.Toggle(Id)); if (Panel==4 || bShowMap) DrawInterface(); }
        else if (Panel!=0 && Panel!=6 && Panel!=7 && Panel!=8 && Panel!=9 && Panel!=10) { Panel=0; DrawInterface(); }
    }
}

void AStudioPawn::MouseDown()
{
    APlayerController* PC=Cast<APlayerController>(GetController());
    float X,Y;
    if (PC && !bPressed[0] && PC->GetMousePosition(X,Y))
    {
        bMouse=true;
        TouchDown(ETouchIndex::Touch1,FVector(X,Y,0));
    }
}

void AStudioPawn::MouseUp()
{
    if (bMouse) TouchUp(ETouchIndex::Touch1,FVector(Finger[0].X,Finger[0].Y,0));
    bMouse=false;
}

void AStudioPawn::ZoomIn() { Zoom=bWalk?0.:FMath::Max(38.,Zoom*.84); }
void AStudioPawn::ZoomOut() { Zoom=bWalk?0.:FMath::Min(Studio.SceneId==2?22000.:3700.,Zoom/.84); }
void AStudioPawn::Back()
{
    if (bClean) bClean=false;
    else if (Panel!=0) { Panel=0; Studio.bFurnitureEdit=false; }
    else if (bWalk)
    {
        bWalk=false; Studio.bTourWalk=false; Studio.RefreshFloorVisibility();
        TakeView(0,true);
    }
    else if (Studio.SceneId!=0) { ChooseScene(0); return; }
    else { TakeView(0); ShowMessage(TEXT("חזרה למבט הראשי")); }
    DrawInterface();
}
