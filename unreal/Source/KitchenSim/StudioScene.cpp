#include "StudioScene.h"
#include "Components/SpotLightComponent.h"
#include "Dom/JsonObject.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"
#include "Misc/DateTime.h"

namespace StudioReader
{
using FObject = TSharedPtr<FJsonObject>;
using FValues = TArray<TSharedPtr<FJsonValue>>;

FVector Triple(const FValues& A, int32 Start = 0)
{
    return FVector(A[Start]->AsNumber(), A[Start+1]->AsNumber(), A[Start+2]->AsNumber());
}

FVector4 Rect(const FValues& A)
{
    return FVector4(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber(), A[3]->AsNumber());
}

FTransform Transform(const FValues& A)
{
    const FQuat Q(A[3]->AsNumber(), A[4]->AsNumber(), A[5]->AsNumber(), A[6]->AsNumber());
    return FTransform(Q.GetNormalized(), Triple(A), Triple(A, 7));
}

FLinearColor Colour(const FObject& Item)
{
    const FVector V = Triple(Item->GetArrayField(TEXT("colour")));
    return FLinearColor(V.X, V.Y, V.Z);
}

void Palette(const FObject& Root, const TCHAR* Key, TArray<FStudioFinish>& Out)
{
    if (!Root->HasField(Key)) return;
    for (const auto& Value : Root->GetArrayField(Key))
    {
        const FObject Item = Value->AsObject();
        Out.Add(FStudioFinish{Item->GetStringField(TEXT("name")), Colour(Item), Item->GetBoolField(TEXT("wood"))});
    }
}

constexpr int32 Stride = 48;
bool ReadMesh(const FObject& Item, const TArray<uint8>& Data, FProcMeshSection& Section)
{
    const int32 Offset = Item->GetIntegerField(TEXT("offset"));
    const int32 N = Item->GetIntegerField(TEXT("vertices"));
    const int32 Count = Item->GetIntegerField(TEXT("indices"));
    if (Offset < 0 || N < 3 || Count < 3 || Count % 3 != 0 ||
        int64(Offset) + int64(N) * Stride + int64(Count) * 4 > Data.Num()) return false;

    Section.ProcVertexBuffer.SetNumUninitialized(N);
    for (int32 I = 0; I < N; ++I)
    {
        const uint8* Src = Data.GetData() + Offset + I * Stride;
        float F[11];
        FMemory::Memcpy(F, Src, sizeof(F));
        FProcMeshVertex V;
        V.Position = FVector(F[0], F[1], F[2]);
        V.Normal = FVector(F[3], F[4], F[5]);
        V.UV0 = FVector2D(F[6], F[7]);
        V.Tangent = FProcMeshTangent(FVector(F[8], F[9], F[10]), Src[47] != 0);
        V.Color = FColor(Src[44], Src[45], Src[46], 255);
        Section.SectionLocalBox += V.Position;
        Section.ProcVertexBuffer[I] = V;
    }
    Section.ProcIndexBuffer.SetNumUninitialized(Count);
    FMemory::Memcpy(Section.ProcIndexBuffer.GetData(), Data.GetData()+Offset+N*Stride, Count*4);
    for (uint32 I : Section.ProcIndexBuffer) if (I >= uint32(N)) return false;
    Section.bEnableCollision = false;
    return true;
}
}

void FStudioScene::ClearFurnitureMeshes()
{
    for (FStudioFurnitureItem& Item : Furniture)
    {
        if (Item.Mesh) { Item.Mesh->DestroyComponent(); Item.Mesh = nullptr; Item.Finish = nullptr; }
    }
}

void FStudioScene::Clear()
{
    ClearFurnitureMeshes();
    ClearOverlays();
    for (UProceduralMeshComponent* Shell : DistrictShells) if (Shell) Shell->DestroyComponent();
    DistrictShells.Reset();
    for (FStudioPart& Part : Parts) if (Part.Mesh) Part.Mesh->DestroyComponent();
    for (USpotLightComponent* Lamp : Lamps) if (Lamp) Lamp->DestroyComponent();
    Blocks.Reset(); Parts.Reset(); Lamps.Reset(); Views.Reset(); Actions.Reset(); ActionIds.Reset();
    Paints.Reset(); Stones.Reset(); District.Reset(); Floors.Reset(); Destinations.Reset();
    Furniture.Reset(); ShellTemplates.Reset(); Overlays.Reset();
    WallFinishes.Reset(); FloorFinishes.Reset(); SavedLayouts.Reset(); Rooms.Reset();
    UndoStack.Reset(); RedoStack.Reset();
    Host = nullptr; bTourWalk = false; bFurnitureEdit = false; TourFloor = 0; ActiveUnit = INDEX_NONE;
    ActiveDestination.Empty();
}

bool FStudioScene::LoadTour(const TSharedPtr<FJsonObject>& Root)
{
    using namespace StudioReader;
    if (!Root->HasField(TEXT("tour"))) return true; // kitchen/home stay valid without tour
    const FObject Tour = Root->GetObjectField(TEXT("tour"));
    StoreyCm = Tour->GetNumberField(TEXT("storey"));
    EyeHeightCm = Tour->GetNumberField(TEXT("eyeHeight"));
    TourRadius = Tour->GetNumberField(TEXT("radius"));
    Radius = TourRadius;
    DefaultDestination = Tour->GetStringField(TEXT("defaultDestination"));
    if (Root->HasField(TEXT("district")))
    {
        for (const auto& Value : Root->GetArrayField(TEXT("district")))
        {
            const FObject B = Value->AsObject();
            FStudioDistrictBuilding& D = District.AddDefaulted_GetRef();
            D.Id = B->GetStringField(TEXT("id"));
            D.Offset = Triple(B->GetArrayField(TEXT("offset")));
            D.Yaw = B->GetNumberField(TEXT("yaw"));
            D.bPrimary = B->GetBoolField(TEXT("primary"));
            D.bMirror = B->HasField(TEXT("mirror")) && B->GetBoolField(TEXT("mirror"));
            if (B->HasField(TEXT("footprint"))) D.Footprint = Rect(B->GetArrayField(TEXT("footprint")));
        }
    }
    for (const auto& Value : Tour->GetArrayField(TEXT("floors")))
    {
        const FObject F = Value->AsObject();
        FStudioFloor& Floor = Floors.AddDefaulted_GetRef();
        Floor.Level = F->GetIntegerField(TEXT("level"));
        Floor.Label = F->GetStringField(TEXT("he"));
        Floor.Elevation = F->GetNumberField(TEXT("elevation"));
        for (const auto& BlockValue : F->GetArrayField(TEXT("blocks")))
        {
            const FObject Block = BlockValue->AsObject();
            FStudioBlock& Out = Floor.Blocks.AddDefaulted_GetRef();
            Out.Bounds = Rect(Block->GetArrayField(TEXT("bounds")));
            Out.MinY = Block->HasField(TEXT("minY")) ? Block->GetNumberField(TEXT("minY")) : Floor.Elevation;
            Out.MaxY = Block->HasField(TEXT("maxY")) ? Block->GetNumberField(TEXT("maxY")) : Floor.Elevation + StoreyCm;
            const FString Action = Block->GetStringField(TEXT("action"));
            if (const int32* Slot = ActionIds.Find(Action)) Out.Action = *Slot;
        }
        for (const auto& Dom : F->GetArrayField(TEXT("domains")))
            Floor.Domains.Add(Rect(Dom->AsArray()));
        for (const auto& LiftValue : F->GetArrayField(TEXT("lifts")))
        {
            const FObject L = LiftValue->AsObject();
            FStudioLift& Lift = Floor.Lifts.AddDefaulted_GetRef();
            Lift.Id = L->GetStringField(TEXT("id"));
            Lift.Door = Triple(L->GetArrayField(TEXT("door")));
            Lift.Eye = Triple(L->GetArrayField(TEXT("eye")));
            Lift.Look = Triple(L->GetArrayField(TEXT("look")));
            Lift.CallRadius = L->HasField(TEXT("callRadius")) ? L->GetNumberField(TEXT("callRadius")) : 205;
        }
        for (const auto& UnitValue : F->GetArrayField(TEXT("units")))
        {
            const FObject U = UnitValue->AsObject();
            FStudioUnit& Unit = Floor.Units.AddDefaulted_GetRef();
            Unit.Number = U->GetIntegerField(TEXT("number"));
            Unit.Destination = U->GetStringField(TEXT("destination"));
            Unit.bDuplex = U->GetBoolField(TEXT("duplex"));
            Unit.Eye = Triple(U->GetArrayField(TEXT("eye")));
            Unit.Look = Triple(U->GetArrayField(TEXT("look")));
            Unit.Bounds = Rect(U->GetArrayField(TEXT("bounds")));
            if (U->HasField(TEXT("polygon")))
            {
                for (const auto& P : U->GetArrayField(TEXT("polygon")))
                {
                    const FValues A = P->AsArray();
                    Unit.Polygon.Add(FVector2D(A[0]->AsNumber(), A[1]->AsNumber()));
                }
            }
        }
        if (F->HasField(TEXT("map")))
        {
            const FObject Map = F->GetObjectField(TEXT("map"));
            auto ReadPoly = [](const FValues& Ring)
            {
                TArray<FVector2D> Out;
                for (const auto& P : Ring)
                {
                    const FValues A = P->AsArray();
                    if (A.Num() >= 2) Out.Add(FVector2D(A[0]->AsNumber(), A[1]->AsNumber()));
                }
                return Out;
            };
            if (Map->HasField(TEXT("walls")))
                for (const auto& Wall : Map->GetArrayField(TEXT("walls")))
                    Floor.Map.Walls.Add(ReadPoly(Wall->AsArray()));
            if (Map->HasField(TEXT("doors")))
            {
                for (const auto& DoorValue : Map->GetArrayField(TEXT("doors")))
                {
                    const FObject D = DoorValue->AsObject();
                    FStudioMapDoor& Door = Floor.Map.Doors.AddDefaulted_GetRef();
                    Door.Id = D->GetStringField(TEXT("id"));
                    Door.bDefaultOpen = !D->HasField(TEXT("defaultOpen")) || D->GetBoolField(TEXT("defaultOpen"));
                    Door.Closed = ReadPoly(D->GetArrayField(TEXT("closed")));
                    Door.Open = ReadPoly(D->GetArrayField(TEXT("open")));
                }
            }
        }
    }
    for (const auto& Value : Tour->GetArrayField(TEXT("destinations")))
    {
        const FObject D = Value->AsObject();
        FStudioDestination& Dest = Destinations.AddDefaulted_GetRef();
        Dest.Id = D->GetStringField(TEXT("id"));
        Dest.Label = D->GetStringField(TEXT("he"));
        Dest.Floor = D->GetIntegerField(TEXT("floor"));
        double UnitNumber = 0;
        Dest.Unit = D->TryGetNumberField(TEXT("unit"), UnitNumber) ? int32(UnitNumber) : INDEX_NONE;
        Dest.Eye = Triple(D->GetArrayField(TEXT("eye")));
        Dest.Look = Triple(D->GetArrayField(TEXT("look")));
    }
    return !Floors.IsEmpty() && !Destinations.IsEmpty();
}

void FStudioScene::SpawnDistrictShells()
{
    if (!Host || ShellTemplates.IsEmpty()) return;
    for (const FStudioDistrictBuilding& Building : District)
    {
        if (Building.bPrimary) continue;
        const FTransform Xform(FRotator(0, Building.Yaw, 0), Building.Offset,
            Building.bMirror ? FVector(-1,1,1) : FVector::OneVector);
        for (const FStudioPart& Template : ShellTemplates)
        {
            if (!Template.Mesh) continue;
            const FProcMeshSection* Section = Template.Mesh->GetProcMeshSection(0);
            if (!Section) continue;
            UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(Host);
            Host->AddInstanceComponent(Mesh);
            Mesh->SetupAttachment(Host->GetRootComponent());
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(Template.Mesh->bCastDynamicShadow);
            Mesh->SetRelativeTransform(Xform * Template.Closed);
            Mesh->SetProcMeshSection(0, *Section);
            Mesh->SetMaterial(0, Template.Mesh->GetMaterial(0));
            Mesh->RegisterComponent();
            DistrictShells.Add(Mesh);
        }
    }
}

bool FStudioScene::Load(AActor* Owner, int32 Id)
{
    using namespace StudioReader;
    static const TCHAR* Names[] = { TEXT("kitchen"), TEXT("home"), TEXT("building") };
    if (Id < 0 || Id >= int32(UE_ARRAY_COUNT(Names))) return false;
    const FString Path = FPaths::ProjectContentDir() / TEXT("StudioData") / Names[Id];
    FString Json;
    TArray<uint8> Data;
    FObject Root;
    if (!FFileHelper::LoadFileToString(Json, *(Path + TEXT(".json"))) ||
        !FFileHelper::LoadFileToArray(Data, *(Path + TEXT(".mesh"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid() ||
        Root->GetIntegerField(TEXT("format")) != 1 || Root->GetIntegerField(TEXT("stride")) != Stride)
        return false;

    Clear();
    Host = Owner;
    SceneId = Id;
    Palette(Root, TEXT("paints"), Paints);
    Palette(Root, TEXT("stones"), Stones);
    for (const auto& Value : Root->GetArrayField(TEXT("views")))
    {
        const FObject V = Value->AsObject();
        FStudioView& View = Views.AddDefaulted_GetRef();
        View.Label = V->GetStringField(TEXT("name"));
        View.Eye = Triple(V->GetArrayField(TEXT("eye")));
        View.Look = Triple(V->GetArrayField(TEXT("look")));
        View.bWalk = V->HasField(TEXT("walk")) && V->GetBoolField(TEXT("walk"));
        if (V->HasField(TEXT("destination"))) View.Destination = V->GetStringField(TEXT("destination"));
    }
    for (const auto& Value : Root->GetArrayField(TEXT("actions")))
    {
        const FObject A = Value->AsObject();
        FStudioAction& Action = Actions.AddDefaulted_GetRef();
        Action.Id = A->GetStringField(TEXT("id"));
        Action.Label = A->GetStringField(TEXT("label"));
        Action.bDefaultOpen = A->HasField(TEXT("defaultOpen")) && A->GetBoolField(TEXT("defaultOpen"));
        for (const auto& Need : A->GetArrayField(TEXT("needs"))) Action.Dependencies.Add(Need->AsString());
        ActionIds.Add(Action.Id, Actions.Num()-1);
    }
    if (Id==1)
    {
        if (!Root->HasField(TEXT("walk"))) return false;
        const FObject Plan = Root->GetObjectField(TEXT("walk"));
        Radius = Plan->GetNumberField(TEXT("radius"));
        Plot = Rect(Plan->GetArrayField(TEXT("plot")));
        Entry = Rect(Plan->GetArrayField(TEXT("entry")));
        Outside = Rect(Plan->GetArrayField(TEXT("outside")));
        for (const auto& Value : Plan->GetArrayField(TEXT("blocks")))
        {
            const FObject Block = Value->AsObject();
            const int32* Slot = ActionIds.Find(Block->GetStringField(TEXT("action")));
            Blocks.Add(FStudioBlock{Rect(Block->GetArrayField(TEXT("bounds"))), Slot ? *Slot : INDEX_NONE});
        }
    }
    if (Id==2 && !LoadTour(Root)) { Clear(); return false; }
    for (const auto& Value : Root->GetArrayField(TEXT("sections")))
    {
        const FObject M = Value->AsObject();
        FProcMeshSection Section;
        if (!ReadMesh(M, Data, Section)) { Clear(); return false; }
        FStudioPart& Part = Parts.AddDefaulted_GetRef();
        Part.Closed = Transform(M->GetArrayField(TEXT("from")));
        Part.Open = Transform(M->GetArrayField(TEXT("to")));
        Part.Role = M->GetStringField(TEXT("role"));
        Part.Family = M->GetStringField(TEXT("family"));
        Part.Glow = M->GetStringField(TEXT("glow"));
        Part.bDressing = M->GetBoolField(TEXT("dressing"));
        Part.bGlass = M->GetBoolField(TEXT("glass"));
        Part.bShell = M->HasField(TEXT("shell")) && M->GetBoolField(TEXT("shell"));
        Part.Storey = M->HasField(TEXT("storey")) ? M->GetIntegerField(TEXT("storey")) : -1;
        Part.Colour = Colour(M);
        Part.Roughness = M->GetNumberField(TEXT("roughness"));
        Part.Metallic = M->GetNumberField(TEXT("metallic"));
        if (const int32* Slot = ActionIds.Find(M->GetStringField(TEXT("action")))) Part.Action = *Slot;

        Part.Mesh = NewObject<UProceduralMeshComponent>(Owner);
        Owner->AddInstanceComponent(Part.Mesh);
        Part.Mesh->SetupAttachment(Owner->GetRootComponent());
        Part.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part.Mesh->SetCanEverAffectNavigation(false);
        Part.Mesh->SetCastShadow(!Part.bGlass && Part.Glow.IsEmpty());
        Part.Mesh->SetRelativeTransform(Part.Closed);
        Part.Mesh->SetProcMeshSection(0, Section);
        Part.Mesh->RegisterComponent();
        if (Part.bShell) ShellTemplates.Add(Part);
    }
    for (const auto& Value : Root->GetArrayField(TEXT("lamps")))
    {
        USpotLightComponent* Lamp = NewObject<USpotLightComponent>(Owner);
        Owner->AddInstanceComponent(Lamp);
        Lamp->SetupAttachment(Owner->GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(Triple(Value->AsArray()));
        Lamp->SetRelativeRotation(FRotator(-90,0,0));
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetSourceRadius(6.f);
        Lamp->SetAttenuationRadius(480.f);
        Lamp->SetInnerConeAngle(23.f);
        Lamp->SetOuterConeAngle(58.f);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
        Lamps.Add(Lamp);
    }
    if (Id==2)
    {
        SpawnDistrictShells();
        LoadFurnitureCatalog();
        RefreshNamedLayouts();
        OpenDefaultDoors();
        RefreshFloorVisibility();
    }
    if (Id==0 || Id==1)
    {
        LoadStudio();
        RefreshNamedLayouts();
    }
    return !Parts.IsEmpty() && !Views.IsEmpty();
}

bool FStudioScene::ApplyFinishes(int32 Lighting, bool bStrip)
{
    const bool bNight = Lighting == 2;
    const bool bSunset = Lighting == 1;
    const FLinearColor Sky = bNight ? FLinearColor(.018,.025,.048) :
        bSunset ? FLinearColor(.76,.42,.21) : FLinearColor(.54,.59,.66);
    const FLinearColor Warm = bStrip ? FLinearColor(.72,.49,.29) : FLinearColor::Black;
    for (FStudioPart& P : Parts)
    {
        if (P.bDressing) P.Mesh->SetVisibility(bDecor);
        FString Family = P.bGlass ? TEXT("glass") : P.Family;
        FLinearColor Tint = P.Colour;
        const int32 FinishIndex = P.Role == TEXT("upper") ? Upper : Lower;
        if ((P.Role == TEXT("base") || P.Role == TEXT("upper")) && Paints.IsValidIndex(FinishIndex))
        {
            const FStudioFinish& Finish = Paints[FinishIndex];
            Tint = Finish.Tint;
            if (Finish.bWood) Family = TEXT("wood");
        }
        if (P.Role == TEXT("stone") && Stones.IsValidIndex(Stone)) Tint = Stones[Stone].Tint;
        if (!P.Finish || P.AppliedFamily != Family)
        {
            const FString Asset = TEXT("/Game/StudioGenerated/M_") + Family + TEXT(".M_") + Family;
            UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, *Asset);
            if (!Parent) { UE_LOG(LogTemp, Error, TEXT("Missing material %s"), *Asset); return false; }
            P.Finish = UMaterialInstanceDynamic::Create(Parent, P.Mesh);
            P.Mesh->SetMaterial(0, P.Finish);
            P.AppliedFamily = Family;
        }
        P.Finish->SetVectorParameterValue(TEXT("Tint"), Tint);
        if (P.bGlass) continue;
        P.Finish->SetScalarParameterValue(TEXT("Rough"), P.Roughness);
        P.Finish->SetScalarParameterValue(TEXT("Metal"), P.Metallic);
        P.Finish->SetVectorParameterValue(TEXT("Window"), Sky);
        P.Finish->SetVectorParameterValue(TEXT("LED"), Warm);
        const FLinearColor Glow = P.Glow == TEXT("lamp") ? FLinearColor(2.4,1.85,1.25) :
            P.Glow == TEXT("strip") ? Warm * 3.2f : FLinearColor::Black;
        P.Finish->SetVectorParameterValue(TEXT("Glow"), Glow);
    }
    for (USpotLightComponent* Lamp : Lamps)
    {
        Lamp->SetLightColor(bNight ? FLinearColor(1,.64,.35) : FLinearColor(1,.85,.69));
        Lamp->SetIntensity(bNight ? 36.f : bSunset ? 23.f : 12.f);
    }
    ApplyHomeFinishes();
    SetOverlayVisible();
    return true;
}

void FStudioScene::SetTarget(int32 Index, bool bOpen)
{
    FStudioAction& A = Actions[Index];
    if (A.bOpen == bOpen) return;
    A.bOpen = bOpen;
    if (bOpen)
    {
        for (const FString& Need : A.Dependencies)
            if (const int32* Parent = ActionIds.Find(Need)) SetTarget(*Parent, true);
    }
    else
    {
        for (int32 I=0; I<Actions.Num(); ++I)
            if (Actions[I].Dependencies.Contains(A.Id)) SetTarget(I, false);
    }
}

FString FStudioScene::Toggle(int32 Index)
{
    if (!Actions.IsValidIndex(Index)) return FString();
    SetTarget(Index,!Actions[Index].bOpen);
    return Actions[Index].Label;
}

void FStudioScene::CloseAll()
{
    for (FStudioAction& A : Actions) A.bOpen = false;
}

void FStudioScene::OpenDefaultDoors()
{
    for (int32 I=0; I<Actions.Num(); ++I)
    {
        if (!Actions[I].bDefaultOpen) continue;
        Actions[I].bOpen = true;
        Actions[I].Amount = 1.f;
    }
    for (FStudioPart& P : Parts)
        if (P.Action != INDEX_NONE && Actions.IsValidIndex(P.Action) && Actions[P.Action].bDefaultOpen)
            P.Mesh->SetRelativeTransform(P.Open);
}

void FStudioScene::Advance(float Delta)
{
    TBitArray<> Changed(false,Actions.Num());
    for (int32 I=0; I<Actions.Num(); ++I)
    {
        FStudioAction& A = Actions[I];
        if (A.Amount == (A.bOpen ? 1.f : 0.f)) continue;
        bool bWait = false;
        if (A.bOpen)
        {
            for (const FString& Need : A.Dependencies)
                if (const int32* P = ActionIds.Find(Need)) bWait |= Actions[*P].Amount < .96f;
        }
        else
        {
            for (const FStudioAction& B : Actions) bWait |= B.Amount > .02f && B.Dependencies.Contains(A.Id);
        }
        if (bWait) continue;
        A.Amount = FMath::Clamp(A.Amount + (A.bOpen ? 1.f : -1.f) * Delta * 2.25f,0.f,1.f);
        Changed[I] = true;
    }
    for (const FStudioPart& P : Parts)
    {
        if (P.Action == INDEX_NONE || !Changed[P.Action]) continue;
        const float T = Actions[P.Action].Amount;
        FTransform Pose;
        Pose.Blend(P.Closed,P.Open,T*T*(3.f-2.f*T));
        P.Mesh->SetRelativeTransform(Pose);
    }
}

int32 FStudioScene::Pick(const FVector& Origin, const FVector& Direction) const
{
    int32 Target = INDEX_NONE;
    double Distance = 20000;
    for (const FStudioPart& P : Parts)
    {
        if (P.bGlass || !P.Mesh || !P.Mesh->IsVisible()) continue;
        const FTransform& Pose = P.Mesh->GetComponentTransform();
        const FVector A = Pose.InverseTransformPosition(Origin);
        const FVector B = Pose.InverseTransformPosition(Origin + Direction * Distance);
        const FProcMeshSection* S = P.Mesh->GetProcMeshSection(0);
        if (!S || !FMath::LineBoxIntersection(S->SectionLocalBox.ExpandBy(.05),A,B,B-A)) continue;
        const auto& V = S->ProcVertexBuffer;
        const auto& Ind = S->ProcIndexBuffer;
        for (int32 I=0; I<Ind.Num(); I+=3)
        {
            FVector Hit,Normal;
            if (!FMath::SegmentTriangleIntersection(A,B,V[Ind[I]].Position,V[Ind[I+1]].Position,
                V[Ind[I+2]].Position,Hit,Normal)) continue;
            const double D = (Pose.TransformPosition(Hit)-Origin).Size();
            if (D < Distance) { Distance = D; Target = P.Action; }
        }
    }
    return Target;
}

const FStudioFloor* FStudioScene::CurrentFloor() const
{
    for (const FStudioFloor& Floor : Floors) if (Floor.Level == TourFloor) return &Floor;
    return Floors.IsEmpty() ? nullptr : &Floors[0];
}

void FStudioScene::RefreshFloorVisibility()
{
    if (SceneId != 2) return;
    for (FStudioPart& P : Parts)
    {
        if (!P.Mesh) continue;
        // Shells and untagged envelope stay on. Interiors for the active floor
        // (and the floor above for stair wells) stay visible while walking.
        const bool bShow = P.bShell || P.Storey < 0 || !bTourWalk ||
            P.Storey == TourFloor || P.Storey == TourFloor + 1 || P.Storey == TourFloor - 1;
        P.Mesh->SetVisibility(bShow);
    }
}

void FStudioScene::SetTourFloor(int32 Floor)
{
    TourFloor = FMath::Clamp(Floor, 0, FMath::Max(0, Floors.Num() - 1));
    RefreshFloorVisibility();
}

bool FStudioScene::GoToDestination(const FString& Id, FVector& OutEye, FVector& OutLook)
{
    const FStudioDestination* Found = Destinations.FindByPredicate([&](const FStudioDestination& D){ return D.Id == Id; });
    if (!Found) return false;
    OutEye = Found->Eye;
    OutLook = Found->Look;
    ActiveDestination = Found->Id;
    ActiveUnit = Found->Unit;
    SetTourFloor(Found->Floor);
    bTourWalk = true;
    LoadFurnitureLayout(FurnitureScopeKey());
    return true;
}

bool FStudioScene::NearbyLift(const FVector& Eye, FStudioLift& Out) const
{
    const FStudioFloor* Floor = CurrentFloor();
    if (!Floor) return false;
    const FVector2D P(Eye.X, Eye.Y);
    for (const FStudioLift& Lift : Floor->Lifts)
    {
        const double Dist = FVector2D::Distance(P, FVector2D(Lift.Door.X, Lift.Door.Y));
        if (Dist <= Lift.CallRadius) { Out = Lift; return true; }
    }
    return false;
}

bool FStudioScene::RideElevator(const FString& LiftId, int32 Floor, FVector& OutEye, FVector& OutLook)
{
    if (!Floors.IsValidIndex(Floor)) return false;
    const FStudioFloor& Target = Floors[Floor];
    const FStudioLift* Lift = Target.Lifts.FindByPredicate([&](const FStudioLift& L){ return L.Id == LiftId; });
    if (!Lift && Target.Lifts.Num()) Lift = &Target.Lifts[0];
    if (!Lift) return false;
    OutEye = Lift->Eye;
    OutLook = Lift->Look;
    SetTourFloor(Floor);
    ActiveDestination = FString::Printf(TEXT("floor:%d"), Floor);
    ActiveUnit = INDEX_NONE;
    bTourWalk = true;
    return true;
}

bool FStudioScene::CanStand(const FVector& Point) const
{
    if (SceneId == 2) return CanStandTour(Point);
    auto Inside = [&](const FVector4& B){
        return Point.X>=B.X && Point.Y>=B.Y && Point.X<=B.Z && Point.Y<=B.W;
    };
    if (!Inside(Entry) && (!Inside(Plot) || Inside(Outside))) return false;
    for (const FStudioBlock& Block : Blocks)
    {
        if (Actions.IsValidIndex(Block.Action))
        {
            const FStudioAction& A = Actions[Block.Action];
            if (A.Id.StartsWith(TEXT("shutter:")) ? A.Amount < .1f : A.Amount > .9f) continue;
        }
        const FVector4& B = Block.Bounds;
        const double Dx = Point.X - FMath::Clamp(Point.X,B.X,B.Z);
        const double Dy = Point.Y - FMath::Clamp(Point.Y,B.Y,B.W);
        if (Dx*Dx+Dy*Dy < Radius*Radius) return false;
    }
    return true;
}

bool FStudioScene::CanStandTour(const FVector& Point) const
{
    const FStudioFloor* Floor = CurrentFloor();
    if (!Floor) return false;
    auto Inside = [](const FVector4& B, const FVector& P){
        return P.X>=B.X && P.Y>=B.Y && P.X<=B.Z && P.Y<=B.W;
    };
    bool bInDomain = Floor->Domains.IsEmpty();
    for (const FVector4& Domain : Floor->Domains) bInDomain |= Inside(Domain, Point);
    if (!bInDomain) return false;
    const float FeetY = Floor->Elevation;
    for (const FStudioBlock& Block : Floor->Blocks)
    {
        if (Actions.IsValidIndex(Block.Action))
        {
            const FStudioAction& A = Actions[Block.Action];
            if (A.Amount > .9f) continue;
        }
        if (FeetY + EyeHeightCm + 12.f < Block.MinY || FeetY > Block.MaxY + 2.f) continue;
        const FVector4& B = Block.Bounds;
        const double Dx = Point.X - FMath::Clamp(Point.X,B.X,B.Z);
        const double Dy = Point.Y - FMath::Clamp(Point.Y,B.Y,B.W);
        if (Dx*Dx+Dy*Dy < TourRadius*TourRadius) return false;
    }
    for (const FStudioFurnitureItem& Item : Furniture)
    {
        const float Cos = FMath::Cos(FMath::DegreesToRadians(Item.YawDegrees));
        const float Sin = FMath::Sin(FMath::DegreesToRadians(Item.YawDegrees));
        const FVector2D Local(
            Cos*(Point.X-Item.Position.X)+Sin*(Point.Y-Item.Position.Y),
            -Sin*(Point.X-Item.Position.X)+Cos*(Point.Y-Item.Position.Y));
        if (FMath::Abs(Local.X) <= Item.W*.5f + TourRadius && FMath::Abs(Local.Y) <= Item.D*.5f + TourRadius)
            return false;
    }
    return true;
}

FVector FStudioScene::Walk(const FVector& From, const FVector& Step) const
{
    if ((SceneId!=1 && SceneId!=2) || (SceneId==1 && Blocks.IsEmpty()) || (SceneId==2 && Floors.IsEmpty()))
        return From;
    FVector P = From;
    if (!CanStand(P))
    {
        bool bFound=false;
        for (int32 Ring=1; Ring<=30 && !bFound; ++Ring)
        {
            int32 Best=MAX_int32;
            for (int32 X=-Ring; X<=Ring; ++X)
            for (int32 Y=-Ring; Y<=Ring; ++Y)
            {
                const int32 D=X*X+Y*Y;
                if (D>=Best || FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=Ring) continue;
                const FVector Test=From+FVector(X*5.,Y*5.,0.);
                if (CanStand(Test)) { P=Test; Best=D; bFound=true; }
            }
        }
        if (!bFound) return From;
    }
    const int32 Steps=FMath::Max(1,FMath::CeilToInt(Step.Size2D()/6.));
    const FVector Dx(Step.X/Steps,0,0), Dy(0,Step.Y/Steps,0);
    for (int32 I=0; I<Steps; ++I)
    {
        if (CanStand(P+Dx)) P+=Dx;
        if (CanStand(P+Dy)) P+=Dy;
    }
    if (SceneId==2)
    {
        if (const FStudioFloor* Floor = CurrentFloor())
            P.Z = Floor->Elevation + EyeHeightCm;
    }
    return P;
}

bool FStudioScene::LoadFurnitureCatalog()
{
    FurnitureCatalog.Reset();
    FurnitureCategories.Reset();
    FurnitureCategoryLabels.Reset();
    const FString Path = FPaths::ProjectContentDir() / TEXT("StudioData/furniture-catalog.json");
    FString Json;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Json, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
        return false;
    for (const auto& Value : Root->GetArrayField(TEXT("categories")))
    {
        const TSharedPtr<FJsonObject> C = Value->AsObject();
        FurnitureCategories.Add(C->GetStringField(TEXT("id")));
        FurnitureCategoryLabels.Add(C->GetStringField(TEXT("he")));
    }
    for (const auto& Value : Root->GetArrayField(TEXT("kinds")))
    {
        const TSharedPtr<FJsonObject> K = Value->AsObject();
        FStudioFurnitureKind& Kind = FurnitureCatalog.AddDefaulted_GetRef();
        Kind.Id = K->GetStringField(TEXT("id"));
        Kind.Label = K->GetStringField(TEXT("he"));
        Kind.Category = K->GetStringField(TEXT("category"));
        const auto Size = K->GetArrayField(TEXT("size"));
        Kind.SizeCm = FVector(Size[0]->AsNumber(), Size[1]->AsNumber(), Size[2]->AsNumber());
        Kind.BaseCm = K->GetNumberField(TEXT("base"));
        Kind.MinDepthCm = K->GetNumberField(TEXT("minDepth"));
    }
    return !FurnitureCatalog.IsEmpty();
}

FString FStudioScene::FurnitureScopeKey() const
{
    const int32 Unit = ActiveUnit > 0 ? ActiveUnit : 4;
    return FString::Printf(TEXT("4102:%d:%d"), TourFloor, Unit);
}

bool FStudioScene::LoadFurnitureLayout(const FString& ScopeKey)
{
    ClearFurnitureMeshes();
    Furniture.Reset();
    if (!Host) return false;
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Furniture") / (ScopeKey + TEXT(".json"));
    FString Json;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Json, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
        return false;
    for (const auto& Value : Root->GetArrayField(TEXT("items")))
    {
        const TSharedPtr<FJsonObject> I = Value->AsObject();
        FStudioFurnitureItem& Item = Furniture.AddDefaulted_GetRef();
        Item.Id = I->GetStringField(TEXT("id"));
        Item.Kind = I->GetStringField(TEXT("kind"));
        Item.Position = StudioReader::Triple(I->GetArrayField(TEXT("position")));
        Item.YawDegrees = I->GetNumberField(TEXT("yaw"));
        Item.W = I->GetNumberField(TEXT("w"));
        Item.D = I->GetNumberField(TEXT("d"));
        Item.H = I->GetNumberField(TEXT("h"));
        RebuildFurnitureMesh(Item);
    }
    return true;
}

bool FStudioScene::SaveFurnitureLayout(const FString& ScopeKey) const
{
    TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("format"), TEXT("KitchenSimFurnitureLayout"));
    Root->SetNumberField(TEXT("version"), 1);
    Root->SetStringField(TEXT("scope"), ScopeKey);
    TArray<TSharedPtr<FJsonValue>> Items;
    for (const FStudioFurnitureItem& Item : Furniture)
    {
        TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
        Obj->SetStringField(TEXT("id"), Item.Id);
        Obj->SetStringField(TEXT("kind"), Item.Kind);
        TArray<TSharedPtr<FJsonValue>> Pos;
        Pos.Add(MakeShared<FJsonValueNumber>(Item.Position.X));
        Pos.Add(MakeShared<FJsonValueNumber>(Item.Position.Y));
        Pos.Add(MakeShared<FJsonValueNumber>(Item.Position.Z));
        Obj->SetArrayField(TEXT("position"), Pos);
        Obj->SetNumberField(TEXT("yaw"), Item.YawDegrees);
        Obj->SetNumberField(TEXT("w"), Item.W);
        Obj->SetNumberField(TEXT("d"), Item.D);
        Obj->SetNumberField(TEXT("h"), Item.H);
        Items.Add(MakeShared<FJsonValueObject>(Obj));
    }
    Root->SetArrayField(TEXT("items"), Items);
    FString Json;
    const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
        TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json);
    FJsonSerializer::Serialize(Root, Writer);
    const FString Dir = FPaths::ProjectSavedDir() / TEXT("Furniture");
    IFileManager::Get().MakeDirectory(*Dir, true);
    return FFileHelper::SaveStringToFile(Json, *(Dir / (ScopeKey + TEXT(".json"))));
}

void FStudioScene::RebuildFurnitureMesh(FStudioFurnitureItem& Item)
{
    if (!Host) return;
    if (Item.Mesh) { Item.Mesh->DestroyComponent(); Item.Mesh = nullptr; }
    Item.Mesh = NewObject<UProceduralMeshComponent>(Host);
    Host->AddInstanceComponent(Item.Mesh);
    Item.Mesh->SetupAttachment(Host->GetRootComponent());
    Item.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Item.Mesh->SetCastShadow(true);
    const FVector Half(Item.W*.5f, Item.D*.5f, Item.H*.5f);
    TArray<FVector> V = {
        {-Half.X,-Half.Y,-Half.Z},{Half.X,-Half.Y,-Half.Z},{Half.X,Half.Y,-Half.Z},{-Half.X,Half.Y,-Half.Z},
        {-Half.X,-Half.Y,Half.Z},{Half.X,-Half.Y,Half.Z},{Half.X,Half.Y,Half.Z},{-Half.X,Half.Y,Half.Z}
    };
    TArray<int32> Tri = {
        0,2,1, 0,3,2, 4,5,6, 4,6,7,
        0,1,5, 0,5,4, 1,2,6, 1,6,5,
        2,3,7, 2,7,6, 3,0,4, 3,4,7
    };
    TArray<FVector> Normals; Normals.Init(FVector::UpVector, V.Num());
    TArray<FVector2D> UV; for (int32 I=0;I<V.Num();++I) UV.Add(FVector2D(V[I].X/100.f,V[I].Y/100.f));
    TArray<FProcMeshTangent> Tangents; Tangents.Init(FProcMeshTangent(1,0,0), V.Num());
    TArray<FColor> Colours; Colours.Init(FColor(220,210,195), V.Num());
    Item.Mesh->CreateMeshSection(0, V, Tri, Normals, UV, Colours, Tangents, false);
    UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StudioGenerated/M_wood.M_wood"));
    if (!Parent) Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StudioGenerated/M_plain.M_plain"));
    if (Parent)
    {
        Item.Finish = UMaterialInstanceDynamic::Create(Parent, Item.Mesh);
        Item.Finish->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.72f,.62f,.48f));
        Item.Mesh->SetMaterial(0, Item.Finish);
    }
    const FStudioFloor* Floor = CurrentFloor();
    const float Z = (Floor ? Floor->Elevation : 0.f) + Item.H * .5f + Item.Position.Z;
    Item.Mesh->SetRelativeLocationAndRotation(FVector(Item.Position.X, Item.Position.Y, Z),
        FRotator(0, Item.YawDegrees, 0));
    Item.Mesh->RegisterComponent();
}

FString FStudioScene::AddFurniture(AActor* Owner, const FString& KindId, const FVector& At)
{
    const FStudioFurnitureKind* Kind = FurnitureCatalog.FindByPredicate([&](const FStudioFurnitureKind& K){ return K.Id == KindId; });
    if (!Kind || !Owner) return TEXT("סוג הריהוט אינו זמין");
    PushHistory();
    Host = Owner;
    FStudioFurnitureItem& Item = Furniture.AddDefaulted_GetRef();
    Item.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    Item.Kind = Kind->Id;
    Item.W = Kind->SizeCm.X; Item.D = Kind->SizeCm.Y; Item.H = Kind->SizeCm.Z;
    const FVector Snapped = SnapFurniture(At);
    Item.Position = FVector(Snapped.X, Snapped.Y, Kind->BaseCm);
    Item.YawDegrees = 0;
    RebuildFurnitureMesh(Item);
    SaveFurnitureLayout(FurnitureScopeKey());
    const FString Hint = PlacementHint(Furniture.Num()-1);
    return Hint.IsEmpty() ? Kind->Label : Kind->Label + TEXT(" · ") + Hint;
}

void FStudioScene::RemoveFurniture(int32 Index)
{
    if (!Furniture.IsValidIndex(Index)) return;
    PushHistory();
    if (Furniture[Index].Mesh) Furniture[Index].Mesh->DestroyComponent();
    Furniture.RemoveAt(Index);
    SaveFurnitureLayout(FurnitureScopeKey());
}

void FStudioScene::MoveFurniture(int32 Index, const FVector& At, float YawDegrees, bool bRecord)
{
    if (!Furniture.IsValidIndex(Index)) return;
    if (bRecord) PushHistory();
    FStudioFurnitureItem& Item = Furniture[Index];
    const FVector Snapped = SnapFurniture(At);
    Item.Position = FVector(Snapped.X, Snapped.Y, Item.Position.Z);
    Item.YawDegrees = YawDegrees;
    RebuildFurnitureMesh(Item);
    SaveFurnitureLayout(FurnitureScopeKey());
}

int32 FStudioScene::PickFurniture(const FVector& Origin, const FVector& Direction) const
{
    int32 Target = INDEX_NONE;
    double Distance = 20000;
    for (int32 I=0; I<Furniture.Num(); ++I)
    {
        const FStudioFurnitureItem& Item = Furniture[I];
        if (!Item.Mesh || !Item.Mesh->IsVisible()) continue;
        const FTransform& Pose = Item.Mesh->GetComponentTransform();
        const FVector A = Pose.InverseTransformPosition(Origin);
        const FVector B = Pose.InverseTransformPosition(Origin + Direction * Distance);
        const FProcMeshSection* S = Item.Mesh->GetProcMeshSection(0);
        if (!S || !FMath::LineBoxIntersection(S->SectionLocalBox.ExpandBy(.05),A,B,B-A)) continue;
        const double D = FVector::Dist(Origin, Pose.GetLocation());
        if (D < Distance) { Distance = D; Target = I; }
    }
    return Target;
}

TArray<FStudioFurnitureItem> FStudioScene::SnapshotFurniture() const
{
    TArray<FStudioFurnitureItem> Copy = Furniture;
    for (FStudioFurnitureItem& Item : Copy) { Item.Mesh = nullptr; Item.Finish = nullptr; }
    return Copy;
}

void FStudioScene::RestoreFurniture(const TArray<FStudioFurnitureItem>& Items)
{
    ClearFurnitureMeshes();
    Furniture = Items;
    for (FStudioFurnitureItem& Item : Furniture)
    {
        Item.Mesh = nullptr;
        Item.Finish = nullptr;
        RebuildFurnitureMesh(Item);
    }
}

void FStudioScene::PushHistory()
{
    UndoStack.Add(SnapshotFurniture());
    if (UndoStack.Num() > 40) UndoStack.RemoveAt(0);
    RedoStack.Reset();
}

bool FStudioScene::UndoFurniture()
{
    if (UndoStack.IsEmpty()) return false;
    RedoStack.Add(SnapshotFurniture());
    RestoreFurniture(UndoStack.Pop());
    SaveFurnitureLayout(FurnitureScopeKey());
    return true;
}

bool FStudioScene::RedoFurniture()
{
    if (RedoStack.IsEmpty()) return false;
    UndoStack.Add(SnapshotFurniture());
    RestoreFurniture(RedoStack.Pop());
    SaveFurnitureLayout(FurnitureScopeKey());
    return true;
}

FVector FStudioScene::SnapFurniture(const FVector& At) const
{
    FVector P = At;
    if (!bFurnitureSnap) return P;
    P.X = FMath::GridSnap(P.X, 5.f);
    P.Y = FMath::GridSnap(P.Y, 5.f);
    const FStudioFloor* Floor = CurrentFloor();
    if (!Floor) return P;
    for (const FStudioUnit& Unit : Floor->Units)
    {
        if (ActiveUnit > 0 && Unit.Number != ActiveUnit) continue;
        const FVector4& B = Unit.Bounds;
        auto Near = [&](double Value, double Edge){ return FMath::Abs(Value-Edge) < 18.0; };
        if (Near(P.X, B.X)) P.X = B.X + 20.f;
        if (Near(P.X, B.Z)) P.X = B.Z - 20.f;
        if (Near(P.Y, B.Y)) P.Y = B.Y + 20.f;
        if (Near(P.Y, B.W)) P.Y = B.W - 20.f;
    }
    return P;
}

FString FStudioScene::PlacementHint(int32 Index) const
{
    if (!Furniture.IsValidIndex(Index)) return FString();
    const FStudioFurnitureItem& Item = Furniture[Index];
    const FStudioFloor* Floor = CurrentFloor();
    if (!Floor) return FString();
    const FStudioUnit* Unit = Floor->Units.FindByPredicate([&](const FStudioUnit& U){
        return ActiveUnit > 0 ? U.Number == ActiveUnit : true;
    });
    if (Unit)
    {
        const FVector4& B = Unit->Bounds;
        if (Item.Position.X < B.X || Item.Position.X > B.Z || Item.Position.Y < B.Y || Item.Position.Y > B.W)
            return TEXT("הפריט חורג מגבולות הדירה");
    }
    for (const FStudioBlock& Block : Floor->Blocks)
    {
        const FVector4& B = Block.Bounds;
        const double Dx = Item.Position.X - FMath::Clamp(Item.Position.X, B.X, B.Z);
        const double Dy = Item.Position.Y - FMath::Clamp(Item.Position.Y, B.Y, B.W);
        if (Dx*Dx + Dy*Dy < FMath::Square(FMath::Max(Item.W, Item.D) * .35f))
            return TEXT("הפריט קרוב לקיר. בדקו מרווח מעבר");
    }
    for (int32 I=0; I<Furniture.Num(); ++I)
    {
        if (I == Index) continue;
        const FStudioFurnitureItem& Other = Furniture[I];
        if (FMath::Abs(Item.Position.X-Other.Position.X) < (Item.W+Other.W)*.45f &&
            FMath::Abs(Item.Position.Y-Other.Position.Y) < (Item.D+Other.D)*.45f)
            return TEXT("הפריט חופף לרהיט אחר");
    }
    return FString();
}

void FStudioScene::ResizeFurniture(int32 Index, float Dw, float Dd, float Dh)
{
    if (!Furniture.IsValidIndex(Index)) return;
    PushHistory();
    FStudioFurnitureItem& Item = Furniture[Index];
    Item.W = FMath::Clamp(Item.W + Dw, 20.f, 800.f);
    Item.D = FMath::Clamp(Item.D + Dd, 10.f, 800.f);
    Item.H = FMath::Clamp(Item.H + Dh, 20.f, 280.f);
    RebuildFurnitureMesh(Item);
    SaveFurnitureLayout(FurnitureScopeKey());
}

void FStudioScene::DuplicateFurniture(int32 Index)
{
    if (!Furniture.IsValidIndex(Index) || !Host) return;
    PushHistory();
    FStudioFurnitureItem Copy = Furniture[Index];
    Copy.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    Copy.Mesh = nullptr; Copy.Finish = nullptr;
    Copy.Position += FVector(40.f, 40.f, 0.f);
    Furniture.Add(Copy);
    RebuildFurnitureMesh(Furniture.Last());
    SaveFurnitureLayout(FurnitureScopeKey());
}

void FStudioScene::RefreshNamedLayouts()
{
    SavedLayouts.Reset();
    PersonalVariants.Reset();
    const FString Dir = SceneId==2
        ? FPaths::ProjectSavedDir() / TEXT("Furniture/layouts")
        : FPaths::ProjectSavedDir() / TEXT("Studio/variants");
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.json")), true, false);
    Files.Sort();
    for (const FString& File : Files)
    {
        FStudioNamedLayout Entry{FPaths::GetBaseFilename(File), FurnitureScopeKey()};
        if (SceneId==2) SavedLayouts.Add(Entry);
        else PersonalVariants.Add(Entry);
        if (SavedLayouts.Num()+PersonalVariants.Num() >= 6) break;
    }
}

bool FStudioScene::SaveNamedLayout(const FString& Title)
{
    const FString Name = Title.TrimStartAndEnd().Left(60);
    if (Name.IsEmpty()) return false;
    SaveFurnitureLayout(FurnitureScopeKey());
    const FString Src = FPaths::ProjectSavedDir() / TEXT("Furniture") / (FurnitureScopeKey() + TEXT(".json"));
    const FString Dir = FPaths::ProjectSavedDir() / TEXT("Furniture/layouts");
    IFileManager::Get().MakeDirectory(*Dir, true);
    FFileHelper::LoadFileToString(LayoutShelfNote, *Src);
    if (!FFileHelper::SaveStringToFile(LayoutShelfNote, *(Dir / (Name + TEXT(".json"))))) return false;
    RefreshNamedLayouts();
    return true;
}

bool FStudioScene::LoadNamedLayout(int32 Index)
{
    if (!SavedLayouts.IsValidIndex(Index)) return false;
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Furniture/layouts") / (SavedLayouts[Index].Title + TEXT(".json"));
    FString Json;
    if (!FFileHelper::LoadFileToString(Json, *Path)) return false;
    const FString Dest = FPaths::ProjectSavedDir() / TEXT("Furniture") / (FurnitureScopeKey() + TEXT(".json"));
    if (!FFileHelper::SaveStringToFile(Json, *Dest)) return false;
    return LoadFurnitureLayout(FurnitureScopeKey());
}

bool FStudioScene::ExportLayoutFile() const
{
    const FString Dir = FPaths::ProjectSavedDir() / TEXT("Studio");
    IFileManager::Get().MakeDirectory(*Dir, true);
    return SaveFurnitureLayout(FurnitureScopeKey()) &&
        IFileManager::Get().Copy(*(Dir / TEXT("furniture-layout.json")),
            *(FPaths::ProjectSavedDir() / TEXT("Furniture") / (FurnitureScopeKey() + TEXT(".json")))) == COPY_OK;
}

bool FStudioScene::ImportLayoutFile()
{
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Studio/furniture-layout.json");
    FString Json;
    if (!FFileHelper::LoadFileToString(Json, *Path)) return false;
    const FString Dest = FPaths::ProjectSavedDir() / TEXT("Furniture") / (FurnitureScopeKey() + TEXT(".json"));
    return FFileHelper::SaveStringToFile(Json, *Dest) && LoadFurnitureLayout(FurnitureScopeKey());
}

void FStudioScene::ClearOverlays()
{
    for (FStudioOverlay& Point : Overlays)
        if (Point.Mesh) { Point.Mesh->DestroyComponent(); Point.Mesh = nullptr; }
}

bool FStudioScene::LoadStudio()
{
    using namespace StudioReader;
    ClearOverlays();
    Overlays.Reset(); WallFinishes.Reset(); FloorFinishes.Reset(); Rooms.Reset();
    if (!Host) return false;
    const FString Path = FPaths::ProjectContentDir() / TEXT("StudioData/studio.json");
    FString Json; FObject Root;
    if (!FFileHelper::LoadFileToString(Json, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
        return false;
    if (Root->HasField(TEXT("solar")))
    {
        const FObject Solar = Root->GetObjectField(TEXT("solar"));
        SolarDate = Solar->GetStringField(TEXT("date"));
        SolarMinutes = Solar->GetIntegerField(TEXT("minutes"));
    }
    for (const auto& Value : Root->GetArrayField(TEXT("rooms")))
        Rooms.Add(Value->AsObject()->GetStringField(TEXT("he")));
    auto Palette = [&](const TCHAR* Key, TArray<FStudioFinish>& Out)
    {
        for (const auto& Value : Root->GetArrayField(Key))
        {
            const FObject Item = Value->AsObject();
            Out.Add(FStudioFinish{Item->GetStringField(TEXT("he")), StudioReader::Colour(Item), false});
        }
    };
    Palette(TEXT("wallFinishes"), WallFinishes);
    Palette(TEXT("floorFinishes"), FloorFinishes);
    for (const auto& Value : Root->GetArrayField(TEXT("overlays")))
    {
        const FObject P = Value->AsObject();
        if (SceneId==0 && !P->GetStringField(TEXT("layer")).StartsWith(TEXT("kitchen"))) continue;
        if (SceneId==1 && P->GetStringField(TEXT("layer")).StartsWith(TEXT("kitchen"))) continue;
        FStudioOverlay& Point = Overlays.AddDefaulted_GetRef();
        Point.Id = P->GetStringField(TEXT("id"));
        Point.Label = P->GetStringField(TEXT("label"));
        Point.Kind = P->GetStringField(TEXT("kind"));
        Point.Layer = P->GetStringField(TEXT("layer"));
        Point.Room = P->GetStringField(TEXT("room"));
        Point.bMep = P->GetBoolField(TEXT("mep"));
        Point.Position = Triple(P->GetArrayField(TEXT("position")));
        Point.Mesh = NewObject<UProceduralMeshComponent>(Host);
        Host->AddInstanceComponent(Point.Mesh);
        Point.Mesh->SetupAttachment(Host->GetRootComponent());
        Point.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        TArray<FVector> V = {{-6,-6,0},{6,-6,0},{6,6,0},{-6,6,0},{-6,-6,8},{6,-6,8},{6,6,8},{-6,6,8}};
        TArray<int32> Tri = {0,2,1,0,3,2,4,5,6,4,6,7,0,1,5,0,5,4,1,2,6,1,6,5,2,3,7,2,7,6,3,0,4,3,4,7};
        TArray<FVector> N; N.Init(FVector::UpVector, 8);
        TArray<FVector2D> UV; UV.Init(FVector2D::ZeroVector, 8);
        TArray<FProcMeshTangent> Tan; Tan.Init(FProcMeshTangent(1,0,0), 8);
        const FColor Tint = Point.Layer.Contains(TEXT("water")) ? FColor(40,120,200) :
            Point.Layer.Contains(TEXT("lighting")) ? FColor(230,190,70) :
            Point.bMep ? FColor(40,90,160) : FColor(200,70,50);
        TArray<FColor> C; C.Init(Tint, 8);
        Point.Mesh->CreateMeshSection(0, V, Tri, N, UV, C, Tan, false);
        Point.Mesh->SetRelativeLocation(Point.Position);
        Point.Mesh->RegisterComponent();
        Point.Mesh->SetVisibility(false);
    }
    return !Overlays.IsEmpty();
}

void FStudioScene::SetOverlayVisible()
{
    for (FStudioOverlay& Point : Overlays)
    {
        if (!Point.Mesh) continue;
        const bool bShow =
            (bElectrical && Point.Layer.Contains(TEXT("electrical"))) ||
            (bWater && Point.Layer.Contains(TEXT("water"))) ||
            (bLighting && Point.Layer.Contains(TEXT("lighting"))) ||
            (bMep && Point.bMep);
        Point.Mesh->SetVisibility(bShow);
    }
}

void FStudioScene::ApplyHomeFinishes()
{
    if (SceneId != 1) return;
    const FLinearColor Wall = WallFinishes.IsValidIndex(WallFinish) ? WallFinishes[WallFinish].Tint : FLinearColor::White;
    const FLinearColor Floor = FloorFinishes.IsValidIndex(FloorFinish) ? FloorFinishes[FloorFinish].Tint : FLinearColor::White;
    for (FStudioPart& P : Parts)
    {
        if (!P.Finish) continue;
        if (P.Family == TEXT("plaster")) P.Finish->SetVectorParameterValue(TEXT("Tint"), Wall);
        if (P.Family == TEXT("floor") || P.Family == TEXT("wood")) P.Finish->SetVectorParameterValue(TEXT("Tint"), Floor);
    }
}

FString FStudioScene::PlanningReport() const
{
    FString Text = TEXT("דוח תכנון · Kitchen Sim\n");
    Text += FString::Printf(TEXT("חדרים: %d · נקודות שירות: %d\n"), Rooms.Num(), Overlays.Num());
    int32 Electrical=0, Water=0, Lighting=0, Mep=0;
    for (const FStudioOverlay& P : Overlays)
    {
        Electrical += P.Layer.Contains(TEXT("electrical"));
        Water += P.Layer.Contains(TEXT("water"));
        Lighting += P.Layer.Contains(TEXT("lighting"));
        Mep += P.bMep;
    }
    Text += FString::Printf(TEXT("חשמל %d · מים %d · תאורה %d · קבלן %d\n"), Electrical, Water, Lighting, Mep);
    Text += FString::Printf(TEXT("שמש %s · %02d:%02d\n"), *SolarDate, SolarMinutes/60, SolarMinutes%60);
    Text += FString::Printf(TEXT("פריטי ריהוט בעריכה: %d\n"), Furniture.Num());
    for (const FString& Room : Rooms) Text += TEXT("• ") + Room + TEXT("\n");
    return Text;
}

FString FStudioScene::CapturePhoto()
{
    const FString Dir = FPaths::ProjectSavedDir() / TEXT("Studio");
    IFileManager::Get().MakeDirectory(*Dir, true);
    const FString Name = FString::Printf(TEXT("KitchenSim-%s"), *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")));
    const FString Path = Dir / (Name + TEXT(".png"));
    FScreenshotRequest::RequestScreenshot(Path, false, false);
    return Path;
}

bool FStudioScene::SolarAim(FRotator& OutSun, float& OutIntensity, float& OutSky) const
{
    // NOAA solar position at Ofakim, matching src/solar-lighting.mjs.
    TArray<FString> Parts;
    SolarDate.ParseIntoArray(Parts, TEXT("-"));
    const int32 Year = Parts.Num()==3 ? FCString::Atoi(*Parts[0]) : 2026;
    const int32 Month = Parts.Num()==3 ? FCString::Atoi(*Parts[1]) : 5;
    const int32 Day = Parts.Num()==3 ? FCString::Atoi(*Parts[2]) : 15;
    const FDateTime Date(FMath::Clamp(Year,2000,2099), FMath::Clamp(Month,1,12), FMath::Clamp(Day,1,28));
    const int32 Doy = Date.GetDayOfYear();
    const int32 Days = FDateTime::DaysInYear(Date.GetYear());
    const float Lat=31.31f, Lon=34.62f, North=135.f;
    const float Offset = (Date.GetMonth()>=4 && Date.GetMonth()<=10) ? 3.f : 2.f;
    const float Hour = SolarMinutes / 60.f;
    const float Gamma = 2.f * PI / float(Days) * (Doy - 1 + (Hour - 12.f) / 24.f);
    const float Eq = 229.18f * (0.000075f + 0.001868f * FMath::Cos(Gamma) - 0.032077f * FMath::Sin(Gamma)
        - 0.014615f * FMath::Cos(2*Gamma) - 0.040849f * FMath::Sin(2*Gamma));
    const float Decl = 0.006918f - 0.399912f * FMath::Cos(Gamma) + 0.070257f * FMath::Sin(Gamma)
        - 0.006758f * FMath::Cos(2*Gamma) + 0.000907f * FMath::Sin(2*Gamma)
        - 0.002697f * FMath::Cos(3*Gamma) + 0.00148f * FMath::Sin(3*Gamma);
    const float Ha = (SolarMinutes + Eq + 4.f * Lon - 60.f * Offset) / 4.f - 180.f;
    const float LatR = FMath::DegreesToRadians(Lat), HaR = FMath::DegreesToRadians(Ha);
    const float Elev = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(
        FMath::Sin(LatR)*FMath::Sin(Decl)+FMath::Cos(LatR)*FMath::Cos(Decl)*FMath::Cos(HaR), -1.f, 1.f)));
    float Az = FMath::RadiansToDegrees(FMath::Atan2(FMath::Sin(HaR),
        FMath::Cos(HaR)*FMath::Sin(LatR)-FMath::Tan(Decl)*FMath::Cos(LatR))) + 180.f;
    Az = FMath::Fmod(Az + 360.f, 360.f);
    const float Rel = FMath::DegreesToRadians(Az - North);
    const float ElevR = FMath::DegreesToRadians(Elev);
    OutSun = FRotator(-FMath::Max(8.f, Elev), FMath::RadiansToDegrees(Rel) + 180.f, 0.f);
    const float Amount = FMath::Clamp(FMath::Sin(ElevR), 0.f, 1.f);
    OutIntensity = Amount > 0.f ? 4.2f * FMath::Sqrt(Amount) : 0.12f;
    OutSky = Amount > 0.f ? 1.42f : 0.31f;
    return true;
}

bool FStudioScene::SavePersonalVariant(const FString& Title)
{
    const FString Name = Title.TrimStartAndEnd().Left(60);
    if (Name.IsEmpty() || (SceneId!=0 && SceneId!=1)) return false;
    TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("format"), TEXT("KitchenSimVariant"));
    Root->SetNumberField(TEXT("scene"), SceneId);
    Root->SetNumberField(TEXT("lower"), Lower);
    Root->SetNumberField(TEXT("upper"), Upper);
    Root->SetNumberField(TEXT("stone"), Stone);
    Root->SetNumberField(TEXT("wall"), WallFinish);
    Root->SetNumberField(TEXT("floor"), FloorFinish);
    Root->SetStringField(TEXT("solarDate"), SolarDate);
    Root->SetNumberField(TEXT("solarMinutes"), SolarMinutes);
    Root->SetBoolField(TEXT("electrical"), bElectrical);
    Root->SetBoolField(TEXT("water"), bWater);
    Root->SetBoolField(TEXT("lighting"), bLighting);
    Root->SetBoolField(TEXT("mep"), bMep);
    FString Json;
    const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
        TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json);
    FJsonSerializer::Serialize(Root, Writer);
    const FString Dir = FPaths::ProjectSavedDir() / TEXT("Studio/variants");
    IFileManager::Get().MakeDirectory(*Dir, true);
    if (!FFileHelper::SaveStringToFile(Json, *(Dir / (Name + TEXT(".json"))))) return false;
    RefreshNamedLayouts();
    return true;
}

bool FStudioScene::LoadPersonalVariant(int32 Index)
{
    if (!PersonalVariants.IsValidIndex(Index)) return false;
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Studio/variants") / (PersonalVariants[Index].Title + TEXT(".json"));
    FString Json;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Json, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
        return false;
    Lower = Root->GetIntegerField(TEXT("lower"));
    Upper = Root->GetIntegerField(TEXT("upper"));
    Stone = Root->GetIntegerField(TEXT("stone"));
    WallFinish = Root->GetIntegerField(TEXT("wall"));
    FloorFinish = Root->GetIntegerField(TEXT("floor"));
    SolarDate = Root->GetStringField(TEXT("solarDate"));
    SolarMinutes = Root->GetIntegerField(TEXT("solarMinutes"));
    bElectrical = Root->GetBoolField(TEXT("electrical"));
    bWater = Root->GetBoolField(TEXT("water"));
    bLighting = Root->GetBoolField(TEXT("lighting"));
    bMep = Root->GetBoolField(TEXT("mep"));
    SetOverlayVisible();
    ApplyHomeFinishes();
    return true;
}
