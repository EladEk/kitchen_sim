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

// Named AsRect to avoid clashing with SlateCore's forward-declared ::Rect.
FVector4 AsRect(const FValues& A)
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
    ClearYardMeshes();
    ClearCameraMeshes();
    for (UProceduralMeshComponent* Shell : DistrictShells) if (Shell) Shell->DestroyComponent();
    DistrictShells.Reset();
    for (FStudioPart& Part : Parts) if (Part.Mesh) Part.Mesh->DestroyComponent();
    for (USpotLightComponent* Lamp : Lamps) if (Lamp) Lamp->DestroyComponent();
    Blocks.Reset(); DefaultHomeBlocks.Reset(); Parts.Reset(); Lamps.Reset(); Views.Reset(); Actions.Reset(); ActionIds.Reset();
    Paints.Reset(); Stones.Reset(); District.Reset(); Floors.Reset(); Destinations.Reset();
    Furniture.Reset(); ShellTemplates.Reset(); Overlays.Reset();
    WallFinishes.Reset(); FloorFinishes.Reset(); SavedLayouts.Reset(); Rooms.Reset();
    FenceRuns.Reset(); YardPlot.Reset(); YardHouse.Reset(); YardAc.Reset();
    Cameras.Reset(); CameraWalls.Reset(); CameraTargets.Reset();
    SheetLong.Reset(); SheetShort.Reset(); SheetUppers.Reset(); SheetIsland.Reset();
    UndoStack.Reset(); RedoStack.Reset();
    Host = nullptr; bTourWalk = false; bFurnitureEdit = false; TourFloor = 0; ActiveUnit = INDEX_NONE;
    ActiveDestination.Empty();
    bYardEdited = false; bCamerasVisible = false; KitchenSheet = 0; TourFeetCm = 0;
    YardError.Empty(); CameraReport.Empty();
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
            if (B->HasField(TEXT("footprint"))) D.Footprint = AsRect(B->GetArrayField(TEXT("footprint")));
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
            Out.Bounds = AsRect(Block->GetArrayField(TEXT("bounds")));
            Out.MinY = Block->HasField(TEXT("minY")) ? Block->GetNumberField(TEXT("minY")) : Floor.Elevation;
            Out.MaxY = Block->HasField(TEXT("maxY")) ? Block->GetNumberField(TEXT("maxY")) : Floor.Elevation + StoreyCm;
            const FString Action = Block->GetStringField(TEXT("action"));
            if (const int32* Slot = ActionIds.Find(Action)) Out.Action = *Slot;
        }
        for (const auto& Dom : F->GetArrayField(TEXT("domains")))
            Floor.Domains.Add(AsRect(Dom->AsArray()));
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
            Unit.Bounds = AsRect(U->GetArrayField(TEXT("bounds")));
            if (U->HasField(TEXT("polygon")))
            {
                for (const auto& P : U->GetArrayField(TEXT("polygon")))
                {
                    const FValues A = P->AsArray();
                    Unit.Polygon.Add(FVector2D(A[0]->AsNumber(), A[1]->AsNumber()));
                }
            }
        }
        ReadFloorStairs(F, Floor);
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
        Plot = AsRect(Plan->GetArrayField(TEXT("plot")));
        Entry = AsRect(Plan->GetArrayField(TEXT("entry")));
        Outside = AsRect(Plan->GetArrayField(TEXT("outside")));
        for (const auto& Value : Plan->GetArrayField(TEXT("blocks")))
        {
            const FObject Block = Value->AsObject();
            const int32* Slot = ActionIds.Find(Block->GetStringField(TEXT("action")));
            FStudioBlock Out;
            Out.Bounds = AsRect(Block->GetArrayField(TEXT("bounds")));
            Out.Action = Slot ? *Slot : INDEX_NONE;
            if (Block->HasField(TEXT("yard"))) Out.Yard = Block->GetStringField(TEXT("yard"));
            Blocks.Add(Out);
        }
        DefaultHomeBlocks = Blocks;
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
        Part.Yard = M->HasField(TEXT("yard")) ? M->GetStringField(TEXT("yard")) : FString();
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
    if (Id==1)
    {
        LoadFurnitureCatalog();
        LoadFurnitureLayout(FurnitureScopeKey());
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
    // District shells copy geometry before finishes exist, so they keep the
    // default WorldGridMaterial unless we push the finished MIDs onto them.
    int32 ShellIndex = 0;
    for (const FStudioDistrictBuilding& Building : District)
    {
        if (Building.bPrimary) continue;
        for (const FStudioPart& Template : ShellTemplates)
        {
            if (!DistrictShells.IsValidIndex(ShellIndex)) break;
            if (Template.Mesh)
            {
                if (UMaterialInterface* Mat = Template.Mesh->GetMaterial(0))
                    DistrictShells[ShellIndex]->SetMaterial(0, Mat);
            }
            ++ShellIndex;
        }
    }
    for (USpotLightComponent* Lamp : Lamps)
    {
        Lamp->SetLightColor(bNight ? FLinearColor(1,.64,.35) : FLinearColor(1,.85,.69));
        Lamp->SetIntensity(bNight ? 36.f : bSunset ? 23.f : 12.f);
    }
    ApplyHomeFinishes();
    SetOverlayVisible();
    if (SceneId==1) ApplyYard();
    if (SceneId==1) SetCamerasVisible(bCamerasVisible);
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
    if (const FStudioFloor* Current = CurrentFloor()) TourFeetCm = Current->Elevation;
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
    const float FeetY = TourFeetCm > 0.f ? TourFeetCm : Floor->Elevation;
    TArray<const FStudioFloor*> Nearby;
    Nearby.Add(Floor);
    if (Floors.IsValidIndex(TourFloor-1)) Nearby.Add(&Floors[TourFloor-1]);
    if (Floors.IsValidIndex(TourFloor+1)) Nearby.Add(&Floors[TourFloor+1]);
    for (const FStudioFloor* NearbyFloor : Nearby)
    for (const FStudioBlock& Block : NearbyFloor->Blocks)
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

FVector FStudioScene::Walk(const FVector& From, const FVector& Step)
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
    if (SceneId==2) ApplyTourHeight(P);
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
    LoadFurnitureLibrary();
    return !FurnitureCatalog.IsEmpty();
}

bool FStudioScene::LoadFurnitureLibrary()
{
    using namespace StudioReader;
    FurnitureModels.Reset();
    FurnitureModelMap.Reset();
    const FString ManifestPath = FPaths::ProjectContentDir() / TEXT("StudioData/furniture-library.json");
    const FString MeshPath = FPaths::ProjectContentDir() / TEXT("StudioData/furniture-library.mesh");
    FString Json;
    TArray<uint8> Data;
    FObject Root;
    if (!FFileHelper::LoadFileToString(Json, *ManifestPath) ||
        !FFileHelper::LoadFileToArray(Data, *MeshPath) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid() ||
        Root->GetStringField(TEXT("format")) != TEXT("KitchenSimFurnitureLibrary"))
        return false;
    if (Root->HasField(TEXT("map")))
    {
        const FObject Map = Root->GetObjectField(TEXT("map"));
        for (const auto& Pair : Map->Values)
            FurnitureModelMap.Add(FString(Pair.Key), Pair.Value->AsString());
    }
    const FObject Models = Root->GetObjectField(TEXT("models"));
    for (const auto& Pair : Models->Values)
    {
        FStudioFurnitureModel& Model = FurnitureModels.Add(FString(Pair.Key));
        for (const auto& PartValue : Pair.Value->AsArray())
        {
            const FObject PartJson = PartValue->AsObject();
            FStudioFurniturePart& Part = Model.Parts.AddDefaulted_GetRef();
            Part.Family = PartJson->GetStringField(TEXT("family"));
            Part.Colour = Colour(PartJson);
            Part.Roughness = PartJson->HasField(TEXT("roughness")) ? PartJson->GetNumberField(TEXT("roughness")) : .55;
            Part.Metallic = PartJson->HasField(TEXT("metallic")) ? PartJson->GetNumberField(TEXT("metallic")) : 0;
            if (!ReadMesh(PartJson, Data, Part.Section)) return false;
        }
    }
    return !FurnitureModels.IsEmpty();
}

FString FStudioScene::FurnitureScopeKey() const
{
    if (SceneId == 1) return TEXT("home");
    const int32 Unit = ActiveUnit > 0 ? ActiveUnit : 4;
    return FString::Printf(TEXT("4102:%d:%d"), TourFloor, Unit);
}

bool FStudioScene::LoadFurnitureLayout(const FString& ScopeKey)
{
    ClearFurnitureMeshes();
    Furniture.Reset();
    if (!Host) return false;
    FString Path = FPaths::ProjectSavedDir() / TEXT("Furniture") / (ScopeKey + TEXT(".json"));
    FString Json;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Json, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
    {
        // Ship the web default layout for apartment 4 / home so the first tour
        // is not an empty shell of placeholder boxes.
        FString Packaged = ScopeKey;
        Packaged.ReplaceInline(TEXT(":"), TEXT("__"));
        Path = FPaths::ProjectContentDir() / TEXT("StudioData/furniture-layouts") / (Packaged + TEXT(".json"));
        if (!FFileHelper::LoadFileToString(Json, *Path) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
            return false;
    }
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

void FStudioScene::AddFurnitureBox(UProceduralMeshComponent* Mesh, int32 Section,
    const FVector& Centre, const FVector& Size, const FLinearColor& Tint,
    const FString& Family, float Rough, float Metal)
{
    const FVector Half = Size * .5f;
    TArray<FVector> V = {
        Centre+FVector(-Half.X,-Half.Y,-Half.Z), Centre+FVector(Half.X,-Half.Y,-Half.Z),
        Centre+FVector(Half.X,Half.Y,-Half.Z), Centre+FVector(-Half.X,Half.Y,-Half.Z),
        Centre+FVector(-Half.X,-Half.Y,Half.Z), Centre+FVector(Half.X,-Half.Y,Half.Z),
        Centre+FVector(Half.X,Half.Y,Half.Z), Centre+FVector(-Half.X,Half.Y,Half.Z)
    };
    TArray<int32> Tri = {
        0,2,1, 0,3,2, 4,5,6, 4,6,7,
        0,1,5, 0,5,4, 1,2,6, 1,6,5,
        2,3,7, 2,7,6, 3,0,4, 3,4,7
    };
    TArray<FVector> Normals; Normals.Init(FVector::UpVector, V.Num());
    TArray<FVector2D> UV; for (const FVector& P : V) UV.Add(FVector2D(P.X/100.f,P.Y/100.f));
    TArray<FProcMeshTangent> Tangents; Tangents.Init(FProcMeshTangent(1,0,0), V.Num());
    TArray<FColor> Colours; Colours.Init(Tint.ToFColor(true), V.Num());
    Mesh->CreateMeshSection(Section, V, Tri, Normals, UV, Colours, Tangents, false);
    const FString Asset = TEXT("/Game/StudioGenerated/M_") + Family + TEXT(".M_") + Family;
    UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, *Asset);
    if (!Parent) Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StudioGenerated/M_plain.M_plain"));
    if (!Parent) return;
    UMaterialInstanceDynamic* Finish = UMaterialInstanceDynamic::Create(Parent, Mesh);
    Finish->SetVectorParameterValue(TEXT("Tint"), Tint);
    Finish->SetScalarParameterValue(TEXT("Rough"), Rough);
    Finish->SetScalarParameterValue(TEXT("Metal"), Metal);
    Mesh->SetMaterial(Section, Finish);
}

bool FStudioScene::BuildLibraryFurnitureMesh(FStudioFurnitureItem& Item)
{
    const FString* ModelName = FurnitureModelMap.Find(Item.Kind);
    const FStudioFurnitureModel* Model = ModelName ? FurnitureModels.Find(*ModelName) : FurnitureModels.Find(Item.Kind);
    if (!Model || Model->Parts.IsEmpty()) return false;
    const FVector Scale(Item.W/100.f, Item.D/100.f, Item.H/100.f);
    for (int32 I=0; I<Model->Parts.Num(); ++I)
    {
        const FStudioFurniturePart& Part = Model->Parts[I];
        FProcMeshSection Section = Part.Section;
        for (FProcMeshVertex& V : Section.ProcVertexBuffer)
        {
            V.Position *= Scale;
            V.Normal = (V.Normal * Scale).GetSafeNormal();
        }
        Section.SectionLocalBox = FBox(ForceInit);
        for (const FProcMeshVertex& V : Section.ProcVertexBuffer) Section.SectionLocalBox += V.Position;
        Item.Mesh->SetProcMeshSection(I, Section);
        FString Family = Part.Family;
        if (!Family.StartsWith(TEXT("scan"))) Family = TEXT("wood");
        const FString Asset = TEXT("/Game/StudioGenerated/M_") + Family + TEXT(".M_") + Family;
        UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, *Asset);
        if (!Parent) Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StudioGenerated/M_wood.M_wood"));
        if (!Parent) continue;
        UMaterialInstanceDynamic* Finish = UMaterialInstanceDynamic::Create(Parent, Item.Mesh);
        Finish->SetVectorParameterValue(TEXT("Tint"), Part.Colour);
        Finish->SetScalarParameterValue(TEXT("Rough"), Part.Roughness);
        Finish->SetScalarParameterValue(TEXT("Metal"), Part.Metallic);
        Item.Mesh->SetMaterial(I, Finish);
        if (I==0) Item.Finish = Finish;
    }
    return true;
}

void FStudioScene::BuildDimensionedFurnitureMesh(FStudioFurnitureItem& Item)
{
    auto Box=[&](int32 Section, float X, float Y, float Z, float W, float D, float H,
        FLinearColor Tint, const TCHAR* Family=TEXT("wood"), float Rough=.55f, float Metal=0.f)
    {
        AddFurnitureBox(Item.Mesh, Section, FVector(X,Y,Z), FVector(W,D,H), Tint, Family, Rough, Metal);
    };
    const FLinearColor Wood(.72f,.62f,.48f), Fabric(.55f,.52f,.46f), Linen(.92f,.90f,.86f),
        Paint(.88f,.86f,.82f), Screen(.08f,.10f,.11f), MetalTint(.45f,.48f,.47f);
    int32 S=0;
    if (Item.Kind==TEXT("sofa") || Item.Kind==TEXT("loveseat") || Item.Kind==TEXT("armchair"))
    {
        const float Arm=FMath::Min(16.f,Item.W*.12f);
        Box(S++,0,0,Item.H*.22f,Item.W,Item.D,Item.H*.30f,Wood);
        Box(S++,0,Item.D*.04f,Item.H*.46f,Item.W-Arm*2,Item.D*.8f,Item.H*.20f,Fabric,TEXT("plain"),.85f);
        Box(S++,0,-Item.D*.39f,Item.H*.70f,Item.W-Arm*2,Item.D*.22f,Item.H*.60f,Fabric,TEXT("plain"),.85f);
        Box(S++,-(Item.W-Arm)*.5f,0,Item.H*.51f,Arm,Item.D,Item.H*.48f,Fabric,TEXT("plain"),.85f);
        Box(S++,(Item.W-Arm)*.5f,0,Item.H*.51f,Arm,Item.D,Item.H*.48f,Fabric,TEXT("plain"),.85f);
    }
    else if (Item.Kind==TEXT("bed") || Item.Kind==TEXT("double_bed") || Item.Kind==TEXT("daybed"))
    {
        const float Head=FMath::Min(9.f,Item.D*.08f), Platform=Item.H*.22f, BaseD=Item.D-Head;
        Box(S++,0,Head*.5f,Platform*.7f,Item.W,BaseD,Platform,Wood);
        Box(S++,0,-(Item.D-Head)*.5f,Item.H*.5f,Item.W,Head,Item.H,Wood);
        Box(S++,0,Head*.5f,Item.H*.34f,Item.W*.97f,BaseD*.98f,Item.H*.24f,Linen,TEXT("plain"),.8f);
        Box(S++,0,Item.D*.10f,Item.H*.48f,Item.W*.98f,BaseD*.76f,Item.H*.08f,Linen,TEXT("plain"),.8f);
    }
    else if (Item.Kind==TEXT("coffee") || Item.Kind==TEXT("side_table") || Item.Kind==TEXT("dining")
        || Item.Kind==TEXT("desk") || Item.Kind==TEXT("console_table") || Item.Kind==TEXT("bench"))
    {
        const float Board=FMath::Min(2.5f,Item.H*.08f), Feet=FMath::Min(6.f,Item.W*.08f);
        Box(S++,0,0,Item.H-Board*.5f,Item.W,Item.D,Board,Wood);
        for (int32 SX : {-1,1}) for (int32 SY : {-1,1})
            Box(S++,SX*(Item.W-Feet)*.41f,SY*(Item.D-Feet)*.41f,(Item.H-Board)*.5f,Feet,Feet,Item.H-Board,MetalTint,TEXT("plain"),.35f,.55f);
        if (Item.Kind==TEXT("desk"))
            Box(S++,Item.W*.29f,-Item.D*.04f,Item.H*.62f,Item.W*.32f,Item.D*.8f,Item.H*.66f,Paint,TEXT("plain"),.45f);
    }
    else if (Item.Kind==TEXT("wardrobe") || Item.Kind==TEXT("shoe_cabinet") || Item.Kind==TEXT("kitchen_tall")
        || Item.Kind==TEXT("kitchen_wall") || Item.Kind==TEXT("kitchen_base") || Item.Kind==TEXT("sideboard")
        || Item.Kind==TEXT("dresser") || Item.Kind==TEXT("nightstand") || Item.Kind==TEXT("tv_console")
        || Item.Kind==TEXT("storage_bench") || Item.Kind==TEXT("bookcase") || Item.Kind==TEXT("cube_storage"))
    {
        Box(S++,0,0,Item.H*.5f,Item.W,Item.D,Item.H,Wood);
        Box(S++,0,Item.D*.48f,Item.H*.5f,Item.W*.96f,FMath::Min(2.f,Item.D*.08f),Item.H*.94f,Paint,TEXT("plain"),.4f);
    }
    else if (Item.Kind==TEXT("media") || Item.Kind==TEXT("tv_stand") || Item.Kind==TEXT("tv_wall"))
    {
        if (Item.Kind!=TEXT("tv_wall"))
            Box(S++,0,0,Item.H*.17f,Item.W,Item.D,Item.H*.34f,Wood);
        Box(S++,0,-Item.D*.1f,Item.H*.69f,Item.W*.86f,FMath::Min(5.f,Item.D*.12f),Item.H*.62f,Screen,TEXT("plain"),.2f,.15f);
    }
    else if (Item.Kind==TEXT("plant") || Item.Kind==TEXT("succulent"))
    {
        Box(S++,0,0,Item.H*.15f,Item.W*.55f,Item.D*.55f,Item.H*.3f,Paint,TEXT("plain"),.55f);
        Box(S++,0,0,Item.H*.64f,Item.W,Item.D,Item.H*.7f,FLinearColor(.35f,.48f,.32f),TEXT("plain"),.9f);
    }
    else if (Item.Kind==TEXT("rug"))
        Box(S++,0,0,FMath::Min(1.5f,Item.H)*.5f,Item.W,Item.D,FMath::Min(1.5f,Item.H),Linen,TEXT("plain"),.9f);
    else if (Item.Kind==TEXT("fridge") || Item.Kind==TEXT("oven") || Item.Kind==TEXT("washer")
        || Item.Kind==TEXT("dishwasher"))
    {
        Box(S++,0,0,Item.H*.5f,Item.W,Item.D,Item.H,Paint,TEXT("plain"),.4f);
        Box(S++,0,Item.D*.48f,Item.H*.5f,Item.W*.96f,FMath::Min(2.f,Item.D*.1f),Item.H*.96f,MetalTint,TEXT("plain"),.3f,.6f);
    }
    else
        Box(S++,0,0,Item.H*.5f,Item.W,Item.D,Item.H,Wood);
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
    if (!BuildLibraryFurnitureMesh(Item))
        BuildDimensionedFurnitureMesh(Item);
    const FStudioFloor* Floor = CurrentFloor();
    const float Base = SceneId==1 ? 0.f : (Floor ? Floor->Elevation : 0.f);
    // Library/dimensioned meshes sit on their local Z=0 feet, not centred.
    const float Z = Base + Item.Position.Z;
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
        FStudioNamedLayout Named{FPaths::GetBaseFilename(File), FurnitureScopeKey()};
        if (SceneId==2) SavedLayouts.Add(Named);
        else PersonalVariants.Add(Named);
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
    LoadStudioExtras(Root);
    if (SceneId==1) ApplyYard();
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
    Text += YardStatus() + TEXT("\n");
    Text += AssessCameras() + TEXT("\n");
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
    TArray<FString> DateParts;
    SolarDate.ParseIntoArray(DateParts, TEXT("-"));
    const int32 Year = DateParts.Num()==3 ? FCString::Atoi(*DateParts[0]) : 2026;
    const int32 Month = DateParts.Num()==3 ? FCString::Atoi(*DateParts[1]) : 5;
    const int32 Day = DateParts.Num()==3 ? FCString::Atoi(*DateParts[2]) : 15;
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

void FStudioScene::ClearYardMeshes()
{
    for (UProceduralMeshComponent* Mesh : YardMeshes) if (Mesh) Mesh->DestroyComponent();
    YardMeshes.Reset();
}

void FStudioScene::ClearCameraMeshes()
{
    for (UProceduralMeshComponent* Mesh : CameraMeshes) if (Mesh) Mesh->DestroyComponent();
    CameraMeshes.Reset();
}

UProceduralMeshComponent* FStudioScene::SpawnBox(const FVector& Centre, const FVector& Size, const FLinearColor& Tint)
{
    if (!Host) return nullptr;
    UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(Host);
    Host->AddInstanceComponent(Mesh);
    Mesh->SetupAttachment(Host->GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(true);
    const FVector Half = Size * .5f;
    TArray<FVector> V = {
        {-Half.X,-Half.Y,-Half.Z},{Half.X,-Half.Y,-Half.Z},{Half.X,Half.Y,-Half.Z},{-Half.X,Half.Y,-Half.Z},
        {-Half.X,-Half.Y,Half.Z},{Half.X,-Half.Y,Half.Z},{Half.X,Half.Y,Half.Z},{-Half.X,Half.Y,Half.Z}
    };
    TArray<int32> Tri = {0,2,1,0,3,2,4,5,6,4,6,7,0,1,5,0,5,4,1,2,6,1,6,5,2,3,7,2,7,6,3,0,4,3,4,7};
    TArray<FVector> N; N.Init(FVector::UpVector, 8);
    TArray<FVector2D> UV; UV.Init(FVector2D::ZeroVector, 8);
    TArray<FProcMeshTangent> Tan; Tan.Init(FProcMeshTangent(1,0,0), 8);
    TArray<FColor> C; C.Init(Tint.ToFColor(true), 8);
    Mesh->CreateMeshSection(0, V, Tri, N, UV, C, Tan, false);
    UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StudioGenerated/M_plain.M_plain"));
    if (Parent)
    {
        UMaterialInstanceDynamic* Finish = UMaterialInstanceDynamic::Create(Parent, Mesh);
        Finish->SetVectorParameterValue(TEXT("Tint"), Tint);
        Mesh->SetMaterial(0, Finish);
    }
    Mesh->SetRelativeLocation(Centre);
    Mesh->RegisterComponent();
    return Mesh;
}

FVector FStudioScene::SourceToUnreal(float X, float Z, float Y) const
{
    return FVector(-Z * 100.f, X * 100.f, Y * 100.f);
}

FVector2D FStudioScene::UnrealToSource(const FVector& Eye) const
{
    return FVector2D(Eye.Y / 100.f, -Eye.X / 100.f);
}

bool FStudioScene::ContainsRect(const FVector4& Rect, const FVector& Point, float Pad) const
{
    return Point.X >= Rect.X - Pad && Point.Y >= Rect.Y - Pad && Point.X <= Rect.Z + Pad && Point.Y <= Rect.W + Pad;
}

void FStudioScene::ReadFloorStairs(const TSharedPtr<FJsonObject>& FloorJson, FStudioFloor& Floor)
{
    using namespace StudioReader;
    if (!FloorJson.IsValid()) return;
    if (FloorJson->HasTypedField<EJson::Object>(TEXT("stair")))
    {
        const FObject Stair = FloorJson->GetObjectField(TEXT("stair"));
        if (Stair.IsValid() && Stair->HasField(TEXT("rect")))
        {
            Floor.bStair = true;
            Floor.StairRect = AsRect(Stair->GetArrayField(TEXT("rect")));
        }
    }
    if (FloorJson->HasTypedField<EJson::Object>(TEXT("duplex")))
    {
        const FObject D = FloorJson->GetObjectField(TEXT("duplex"));
        if (D.IsValid())
        {
            Floor.bDuplex = true;
            Floor.Duplex.Unit = D->GetIntegerField(TEXT("unit"));
            Floor.Duplex.EntryFloor = D->GetIntegerField(TEXT("entryFloor"));
            Floor.Duplex.UpperFloor = D->GetIntegerField(TEXT("upperFloor"));
            Floor.Duplex.LongFlight = AsRect(D->GetArrayField(TEXT("longFlight")));
            Floor.Duplex.ShortFlight = AsRect(D->GetArrayField(TEXT("shortFlight")));
            Floor.Duplex.CornerLanding = AsRect(D->GetArrayField(TEXT("cornerLanding")));
        }
    }
}

bool FStudioScene::ApplyTourHeight(FVector& Eye)
{
    const FStudioFloor* Floor = CurrentFloor();
    if (!Floor) return false;
    auto SourceRect = [](const FVector4& R)
    {
        // Unreal (-z,x)*100 → source min/max metres.
        return FVector4(R.Y / 100.f, -R.Z / 100.f, R.W / 100.f, -R.X / 100.f);
    };
    const FVector2D P = UnrealToSource(Eye);
    auto Contains = [&](const FVector4& Unreal, float Pad)
    {
        const FVector4 S = SourceRect(Unreal);
        return P.X >= S.X - Pad && P.X <= S.Z + Pad && P.Y >= S.Y - Pad && P.Y <= S.W + Pad;
    };
    const FStudioFloor* DuplexFloor = nullptr;
    for (const FStudioFloor& Candidate : Floors) if (Candidate.bDuplex) { DuplexFloor = &Candidate; break; }
    if (DuplexFloor)
    {
        const FStudioDuplexStair& D = DuplexFloor->Duplex;
        const FVector4 Long = SourceRect(D.LongFlight);
        const FVector4 Short = SourceRect(D.ShortFlight);
        const float EntryLvl = D.EntryFloor, UpperLvl = D.UpperFloor;
        if (Contains(D.LongFlight, .035f))
        {
            const float T = FMath::Clamp((Long.W - P.Y) / FMath::Max(.01f, Long.W - Long.Y), 0.f, 1.f);
            const float Y = (EntryLvl + T * .75f) * StoreyCm;
            SetTourFloor(P.Y > Long.W - .08f ? D.EntryFloor : Floor->Level);
            TourFeetCm = Y;
            Eye.Z = Y + EyeHeightCm;
            return true;
        }
        if (Contains(D.CornerLanding, .035f))
        {
            const float Y = (EntryLvl + .75f) * StoreyCm;
            TourFeetCm = Y;
            Eye.Z = Y + EyeHeightCm;
            return true;
        }
        if (Contains(D.ShortFlight, .10f))
        {
            const float T = FMath::Clamp((Short.Z - P.X) / FMath::Max(.01f, Short.Z - Short.X), 0.f, 1.f);
            const float Y = (EntryLvl + .75f + T * .25f) * StoreyCm;
            SetTourFloor(P.X < Short.X + .08f ? D.UpperFloor : Floor->Level);
            TourFeetCm = Y;
            Eye.Z = Y + EyeHeightCm;
            (void)UpperLvl;
            return true;
        }
    }
    if (Floor->bStair && Contains(Floor->StairRect, 0.f))
    {
        const FVector4 S = SourceRect(Floor->StairRect);
        const float Mid = (S.X + S.Z) * .5f;
        const float N = S.Y + 1.55f, End = S.W - 1.14f;
        const bool bWest = P.X < Mid;
        int32 PoseFloor = Floor->Level;
        float Y = Floor->Elevation;
        if (P.Y < N - .01f)
        {
            PoseFloor = bWest ? Floor->Level : FMath::Min(8, Floor->Level + 1);
            Y = PoseFloor * StoreyCm;
        }
        else
        {
            const int32 Base = bWest ? Floor->Level : Floor->Level - 1;
            if (Base >= 0 && Base < 8)
            {
                const float T = FMath::Clamp((P.Y - N) / FMath::Max(.01f, End - N), 0.f, 1.f);
                const float Rise = bWest ? T * .5f : 1.f - T * .5f;
                Y = (Base + Rise) * StoreyCm;
                PoseFloor = P.Y < N + .03f ? (bWest ? Base : Base + 1) : Floor->Level;
            }
        }
        SetTourFloor(PoseFloor);
        TourFeetCm = Y;
        Eye.Z = Y + EyeHeightCm;
        return true;
    }
    TourFeetCm = Floor->Elevation;
    Eye.Z = Floor->Elevation + EyeHeightCm;
    return false;
}

bool FStudioScene::LoadStudioExtras(const TSharedPtr<FJsonObject>& Root)
{
    using namespace StudioReader;
    if (!Root.IsValid()) return false;
    auto ReadItem = [](const FObject& Item, FStudioYardItem& Out)
    {
        if (!Item.IsValid()) return;
        if (Item->HasField(TEXT("x"))) Out.X = Item->GetNumberField(TEXT("x"));
        if (Item->HasField(TEXT("z"))) Out.Z = Item->GetNumberField(TEXT("z"));
        if (Item->HasField(TEXT("w"))) Out.W = Item->GetNumberField(TEXT("w"));
        if (Item->HasField(TEXT("d"))) Out.D = Item->GetNumberField(TEXT("d"));
        if (Item->HasField(TEXT("h"))) Out.H = Item->GetNumberField(TEXT("h"));
    };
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
    if (Root->HasField(TEXT("yard")) && SceneId==1)
    {
        const FObject Yard = Root->GetObjectField(TEXT("yard"));
        const FObject Defaults = Yard->GetObjectField(TEXT("defaults"));
        ReadItem(Defaults->GetObjectField(TEXT("shed")), DefaultShed);
        ReadItem(Defaults->GetObjectField(TEXT("pergola")), DefaultPergola);
        ReadItem(Defaults->GetObjectField(TEXT("fence")), DefaultFence);
        Shed = DefaultShed; Pergola = DefaultPergola; Fence = DefaultFence;
        ShedWallM = Yard->GetNumberField(TEXT("shedWall"));
        ShedDoorWidthM = Yard->GetNumberField(TEXT("shedDoorWidth"));
        FenceCurbM = Yard->GetNumberField(TEXT("fenceCurb"));
        YardGarden = AsRect(Yard->GetArrayField(TEXT("gardenBounds")));
        YardChamber = AsRect(Yard->GetArrayField(TEXT("chamber")));
        YardSafeWindow = AsRect(Yard->GetArrayField(TEXT("safeWindow")));
        YardPorch = AsRect(Yard->GetArrayField(TEXT("porch")));
        YardCourt = AsRect(Yard->GetArrayField(TEXT("court")));
        if (Yard->HasTypedField<EJson::Array>(TEXT("outdoorKitchen")))
            YardKitchen = AsRect(Yard->GetArrayField(TEXT("outdoorKitchen")));
        YardPlot = ReadPoly(Yard->GetArrayField(TEXT("plot")));
        YardHouse = ReadPoly(Yard->GetArrayField(TEXT("house")));
        YardAc.Reset();
        for (const auto& Value : Yard->GetArrayField(TEXT("ac")))
        {
            const FObject Unit = Value->AsObject();
            YardAc.Add(AsRect(Unit->GetArrayField(TEXT("body"))));
            YardAc.Add(AsRect(Unit->GetArrayField(TEXT("front"))));
        }
        FenceRuns.Reset();
        for (const auto& Value : Yard->GetArrayField(TEXT("fenceRuns")))
        {
            const FObject Run = Value->AsObject();
            FStudioYardRun& Out = FenceRuns.AddDefaulted_GetRef();
            Out.Id = Run->GetStringField(TEXT("id"));
            Out.Label = Run->GetStringField(TEXT("he"));
            const FValues A = Run->GetArrayField(TEXT("a")), B = Run->GetArrayField(TEXT("b"));
            Out.A = FVector2D(A[0]->AsNumber(), A[1]->AsNumber());
            Out.B = FVector2D(B[0]->AsNumber(), B[1]->AsNumber());
        }
    }
    if (Root->HasField(TEXT("cameras")) && SceneId==1)
    {
        const FObject Plan = Root->GetObjectField(TEXT("cameras"));
        Cameras.Reset();
        for (const auto& Value : Plan->GetArrayField(TEXT("defaults")))
        {
            const FObject C = Value->AsObject();
            FStudioCamera& Cam = Cameras.AddDefaulted_GetRef();
            Cam.Id = C->GetStringField(TEXT("id"));
            Cam.Label = C->GetStringField(TEXT("label"));
            Cam.Wall = C->GetStringField(TEXT("wall"));
            Cam.T = Cam.DefaultT = C->GetNumberField(TEXT("t"));
            Cam.Yaw = Cam.DefaultYaw = C->GetNumberField(TEXT("yaw"));
            Cam.Tilt = Cam.DefaultTilt = C->GetNumberField(TEXT("tilt"));
            Cam.Height = Cam.DefaultHeight = C->GetNumberField(TEXT("height"));
            const FValues N = C->HasField(TEXT("normalUe")) ? C->GetArrayField(TEXT("normalUe")) : C->GetArrayField(TEXT("normal"));
            Cam.Normal = FVector2D(N[0]->AsNumber(), N[1]->AsNumber());
            if (C->HasField(TEXT("colour")))
            {
                const FVector RGB = Triple(C->GetArrayField(TEXT("colour")));
                Cam.Colour = FLinearColor(RGB.X, RGB.Y, RGB.Z);
            }
        }
        CameraWalls.Reset();
        for (const auto& Value : Plan->GetArrayField(TEXT("walls")))
        {
            const FObject W = Value->AsObject();
            FStudioCameraWall& Wall = CameraWalls.AddDefaulted_GetRef();
            Wall.Id = W->GetStringField(TEXT("id"));
            const FValues A = W->GetArrayField(TEXT("a")), B = W->GetArrayField(TEXT("b"));
            Wall.A = FVector2D(A[0]->AsNumber(), A[1]->AsNumber());
            Wall.B = FVector2D(B[0]->AsNumber(), B[1]->AsNumber());
            Wall.Thickness = W->GetNumberField(TEXT("thickness"));
        }
        CameraTargets.Reset();
        for (const auto& Value : Plan->GetArrayField(TEXT("targets")))
        {
            const FObject T = Value->AsObject();
            FStudioCameraTarget& Target = CameraTargets.AddDefaulted_GetRef();
            Target.Id = T->GetStringField(TEXT("id"));
            Target.Label = T->GetStringField(TEXT("label"));
            Target.Point = Triple(T->GetArrayField(TEXT("point")));
        }
    }
    if (Root->HasField(TEXT("kitchenSheet")) && SceneId==0)
    {
        const FObject Sheet = Root->GetObjectField(TEXT("kitchenSheet"));
        const FObject Room = Sheet->GetObjectField(TEXT("room"));
        SheetLongMm = Room->GetNumberField(TEXT("long"));
        SheetShortMm = Room->GetNumberField(TEXT("short"));
        SheetHeightMm = Room->GetNumberField(TEXT("height"));
        const FObject Island = Sheet->GetObjectField(TEXT("island"));
        SheetIslandX = Island->GetNumberField(TEXT("x"));
        SheetIslandZ = Island->GetNumberField(TEXT("z"));
        SheetIslandW = Island->GetNumberField(TEXT("width"));
        SheetIslandD = Island->GetNumberField(TEXT("depth"));
        auto ReadUnits = [](const FValues& Values, TArray<FStudioSheetUnit>& Out, bool bShort)
        {
            Out.Reset();
            for (const auto& Value : Values)
            {
                const FObject M = Value->AsObject();
                FStudioSheetUnit& Unit = Out.AddDefaulted_GetRef();
                Unit.Id = M->GetStringField(TEXT("id"));
                Unit.Label = M->HasField(TEXT("he")) ? M->GetStringField(TEXT("he")) : Unit.Id;
                Unit.W = M->GetNumberField(TEXT("w"));
                Unit.H = M->HasField(TEXT("h")) ? M->GetNumberField(TEXT("h")) : 0;
                Unit.D = M->HasField(TEXT("d")) ? M->GetNumberField(TEXT("d")) : 0;
                if (bShort && M->HasField(TEXT("z"))) Unit.Z = M->GetNumberField(TEXT("z"));
                if (M->HasField(TEXT("x"))) Unit.X = M->GetNumberField(TEXT("x"));
            }
        };
        ReadUnits(Sheet->GetArrayField(TEXT("long")), SheetLong, false);
        ReadUnits(Sheet->GetArrayField(TEXT("short")), SheetShort, true);
        ReadUnits(Sheet->GetArrayField(TEXT("uppers")), SheetUppers, false);
        ReadUnits(Sheet->GetArrayField(TEXT("islandUnits")), SheetIsland, false);
    }
    return true;
}

FStudioYardItem FStudioScene::CurrentYardItem() const
{
    if (SelectedYard == TEXT("pergola")) return Pergola;
    if (SelectedYard == TEXT("fence")) return Fence;
    return Shed;
}

static bool OverlapsUnreal(const FVector4& A, const FVector4& B)
{
    return A.X < B.Z - .2f && A.Z > B.X + .2f && A.Y < B.W - .2f && A.W > B.Y + .2f;
}

static bool ContainsUnreal(const FVector4& Outer, const FVector4& Inner, float Gap)
{
    return Inner.X >= Outer.X + Gap - .2f && Inner.Z <= Outer.Z - Gap + .2f &&
        Inner.Y >= Outer.Y + Gap - .2f && Inner.W <= Outer.W - Gap + .2f;
}

static bool PointInPoly(const FVector2D& P, const TArray<FVector2D>& Poly)
{
    bool bInside = false;
    for (int32 I=0, J=Poly.Num()-1; I<Poly.Num(); J=I++)
    {
        const FVector2D& A = Poly[I];
        const FVector2D& B = Poly[J];
        if ((A.Y > P.Y) != (B.Y > P.Y) && P.X < (B.X-A.X) * (P.Y-A.Y) / (B.Y-A.Y + KINDA_SMALL_NUMBER) + A.X)
            bInside = !bInside;
    }
    return bInside;
}

FString FStudioScene::YardEditError(const FString& Id, const FStudioYardItem& Item) const
{
    auto ClampOk = [](float V, float Lo, float Hi){ return FMath::IsFinite(V) && V >= Lo && V <= Hi; };
    if (Id == TEXT("fence"))
        return ClampOk(Item.H, .8f, 2.2f) ? FString() : TEXT("יש להזין מידות בטווח המוצג.");
    if (Id == TEXT("pergola"))
    {
        if (!ClampOk(Item.W,1.5f,6.f) || !ClampOk(Item.D,1.5f,6.f) || !ClampOk(Item.H,2.2f,3.4f))
            return TEXT("יש להזין מידות בטווח המוצג.");
    }
    else if (!ClampOk(Item.W,1.9f,4.f) || !ClampOk(Item.D,2.f,4.f) || !ClampOk(Item.H,2.1f,2.6f))
        return TEXT("יש להזין מידות בטווח המוצג.");
    const FVector4 Box(
        SourceToUnreal(Item.X - Item.W*.5f, Item.Z + Item.D*.5f).X,
        SourceToUnreal(Item.X - Item.W*.5f, Item.Z + Item.D*.5f).Y,
        SourceToUnreal(Item.X + Item.W*.5f, Item.Z - Item.D*.5f).X,
        SourceToUnreal(Item.X + Item.W*.5f, Item.Z - Item.D*.5f).Y);
    if (Id == TEXT("pergola"))
    {
        if (!ContainsUnreal(YardGarden, Box, 0.f)) return TEXT("הפרגולה חייבת להישאר ברצועת המשך הריצוף שנבחרה.");
        const float Posts[4][2] = {{Item.X-Item.W*.5f+.12f, Item.Z-Item.D*.5f+.12f},{Item.X+Item.W*.5f-.12f, Item.Z-Item.D*.5f+.12f},
            {Item.X-Item.W*.5f+.12f, Item.Z+Item.D*.5f-.12f},{Item.X+Item.W*.5f-.12f, Item.Z+Item.D*.5f-.12f}};
        for (int32 I=0; I<4; ++I)
        {
            const FVector P = SourceToUnreal(Posts[I][0], Posts[I][1]);
            const FVector4 Post(P.X-7, P.Y-7, P.X+7, P.Y+7);
            if (OverlapsUnreal(Post, YardKitchen)) return TEXT("עמוד הפרגולה חופף למטבח החוץ.");
        }
        return FString();
    }
    FVector4 PlotBox(1e9,1e9,-1e9,-1e9);
    for (const FVector2D& P : YardPlot)
    {
        PlotBox.X = FMath::Min(PlotBox.X, P.X); PlotBox.Y = FMath::Min(PlotBox.Y, P.Y);
        PlotBox.Z = FMath::Max(PlotBox.Z, P.X); PlotBox.W = FMath::Max(PlotBox.W, P.Y);
    }
    if (!ContainsUnreal(PlotBox, Box, 5.f)) return TEXT("המיקום חורג מהאזור האחורי או מגבול החצר.");
    if (OverlapsUnreal(Box, YardChamber)) return TEXT("יש להשאיר את ריבוע הגישה לבור הביוב פנוי.");
    if (OverlapsUnreal(Box, YardSafeWindow)) return TEXT("יש להשאיר את החזית המסומנת מול חלון הממ״ד פנויה.");
    for (const FVector4& Ac : YardAc) if (OverlapsUnreal(Box, Ac)) return TEXT("יש להשאיר את גופי המזגנים ואת שטח האוורור המסומן פנויים.");
    if (OverlapsUnreal(Box, YardPorch) || OverlapsUnreal(Box, YardCourt)) return TEXT("יש להשאיר את יציאת השירות והמעבר לחלון המטבח פנויים.");
    const FVector2D Corners[4] = {
        FVector2D(Box.X,Box.Y), FVector2D(Box.Z,Box.Y), FVector2D(Box.Z,Box.W), FVector2D(Box.X,Box.W)};
    for (const FVector2D& C : Corners) if (PointInPoly(C, YardHouse)) return TEXT("המחסן חופף למבנה הבית.");
    for (const FVector2D& H : YardHouse)
        if (H.X > Box.X && H.X < Box.Z && H.Y > Box.Y && H.Y < Box.W) return TEXT("המחסן חופף למבנה הבית.");
    return FString();
}

FString FStudioScene::ChangeYard(const FString& Id, float Dx, float Dz, float Dw, float Dd, float Dh)
{
    SelectedYard = Id;
    FStudioYardItem Next = Id==TEXT("pergola") ? Pergola : Id==TEXT("fence") ? Fence : Shed;
    if (Dw != 0.f || Dd != 0.f || Dh != 0.f)
    {
        const float OldW = Next.W, OldD = Next.D;
        Next.W += Dw; Next.D += Dd; Next.H += Dh;
        if (Id != TEXT("fence"))
        {
            Next.X += (OldW - Next.W) * .5f;
            Next.Z += Id==TEXT("shed") ? (OldD - Next.D) * .5f : (Next.D - OldD) * .5f;
        }
    }
    if (Id != TEXT("fence")) { Next.X += Dx; Next.Z += Dz; }
    YardError = YardEditError(Id, Next);
    if (!YardError.IsEmpty()) return YardError;
    if (Id==TEXT("pergola")) Pergola = Next;
    else if (Id==TEXT("fence")) Fence = Next;
    else Shed = Next;
    bYardEdited = true;
    ApplyYard();
    return YardStatus();
}

void FStudioScene::ResetYard(const FString& Id)
{
    if (Id==TEXT("pergola")) Pergola = DefaultPergola;
    else if (Id==TEXT("fence")) Fence = DefaultFence;
    else Shed = DefaultShed;
    YardError.Empty();
    bYardEdited = !(FMath::IsNearlyEqual(Shed.X, DefaultShed.X) && FMath::IsNearlyEqual(Shed.W, DefaultShed.W) &&
        FMath::IsNearlyEqual(Pergola.X, DefaultPergola.X) && FMath::IsNearlyEqual(Pergola.W, DefaultPergola.W) &&
        FMath::IsNearlyEqual(Fence.H, DefaultFence.H));
    ApplyYard();
}

void FStudioScene::RebuildYardCollision()
{
    Blocks.RemoveAll([](const FStudioBlock& B){ return B.Yard == TEXT("shed") || B.Yard == TEXT("pergola"); });
    auto AddBox = [&](float MinX, float MinZ, float MaxX, float MaxZ, const FString& Yard, int32 Action)
    {
        FStudioBlock Block;
        Block.Bounds = FVector4(
            SourceToUnreal(MinX, MaxZ).X, SourceToUnreal(MinX, MaxZ).Y,
            SourceToUnreal(MaxX, MinZ).X, SourceToUnreal(MaxX, MinZ).Y);
        Block.Action = Action;
        Block.Yard = Yard;
        Blocks.Add(Block);
    };
    const float Wall = ShedWallM;
    const float MinX = Shed.X - Shed.W*.5f, MaxX = Shed.X + Shed.W*.5f;
    const float MinZ = Shed.Z - Shed.D*.5f, MaxZ = Shed.Z + Shed.D*.5f;
    AddBox(MinX, MinZ, MinX+Wall, MaxZ, TEXT("shed"), INDEX_NONE);
    AddBox(MaxX-Wall, MinZ, MaxX, MaxZ, TEXT("shed"), INDEX_NONE);
    AddBox(MinX, MaxZ-Wall, MaxX, MaxZ, TEXT("shed"), INDEX_NONE);
    const float Door = ShedDoorWidthM;
    const float Left = Shed.X - Door*.5f, Right = Shed.X + Door*.5f;
    AddBox(MinX, MinZ, Left, MinZ+Wall, TEXT("shed"), INDEX_NONE);
    AddBox(Right, MinZ, MaxX, MinZ+Wall, TEXT("shed"), INDEX_NONE);
    const int32* DoorSlot = ActionIds.Find(TEXT("garden-shed:door"));
    AddBox(Left, MinZ, Right, MinZ+Wall, TEXT("shed"), DoorSlot ? *DoorSlot : INDEX_NONE);
    AddBox(MinX+Wall, MinZ+.25f, MinX+Wall+.4f, MinZ+FMath::Min(1.4f, Shed.D-1.01f), TEXT("shed"), INDEX_NONE);
    const float Posts[4][2] = {
        {Pergola.X-Pergola.W*.5f+.12f, Pergola.Z-Pergola.D*.5f+.12f},
        {Pergola.X-Pergola.W*.5f+.12f, Pergola.Z+Pergola.D*.5f-.12f},
        {Pergola.X+Pergola.W*.5f-.12f, Pergola.Z-Pergola.D*.5f+.12f},
        {Pergola.X+Pergola.W*.5f-.12f, Pergola.Z+Pergola.D*.5f-.12f}};
    for (int32 I=0; I<4; ++I)
        AddBox(Posts[I][0]-.07f, Posts[I][1]-.07f, Posts[I][0]+.07f, Posts[I][1]+.07f, TEXT("pergola"), INDEX_NONE);
}

void FStudioScene::ApplyYard()
{
    if (SceneId != 1) return;
    ClearYardMeshes();
    const bool bShowRuntime = bYardEdited;
    for (FStudioPart& Part : Parts)
    {
        if (!Part.Mesh || Part.Yard.IsEmpty()) continue;
        Part.Mesh->SetVisibility(!bShowRuntime);
    }
    if (bShowRuntime)
    {
        const FVector ShedC = SourceToUnreal(Shed.X, Shed.Z, Shed.H*.5f);
        YardMeshes.Add(SpawnBox(ShedC, FVector(Shed.D*100.f, Shed.W*100.f, Shed.H*100.f), FLinearColor(.72f,.68f,.58f)));
        const float PostH = Pergola.H - .15f;
        const float PX[4] = {Pergola.X-Pergola.W*.5f+.12f, Pergola.X+Pergola.W*.5f-.12f, Pergola.X-Pergola.W*.5f+.12f, Pergola.X+Pergola.W*.5f-.12f};
        const float PZ[4] = {Pergola.Z-Pergola.D*.5f+.12f, Pergola.Z-Pergola.D*.5f+.12f, Pergola.Z+Pergola.D*.5f-.12f, Pergola.Z+Pergola.D*.5f-.12f};
        for (int32 I=0; I<4; ++I)
            YardMeshes.Add(SpawnBox(SourceToUnreal(PX[I], PZ[I], PostH*.5f), FVector(14,14,PostH*100.f), FLinearColor(.90f,.87f,.80f)));
        YardMeshes.Add(SpawnBox(SourceToUnreal(Pergola.X, Pergola.Z, Pergola.H-.04f),
            FVector(Pergola.D*100.f, Pergola.W*100.f, 8.f), FLinearColor(.90f,.87f,.80f)));
        for (const FStudioYardRun& Run : FenceRuns)
        {
            const FVector2D Mid = (Run.A + Run.B) * .5f;
            const FVector2D Dir = Run.B - Run.A;
            const float Len = Dir.Size();
            UProceduralMeshComponent* Mesh = SpawnBox(
                FVector(Mid.X, Mid.Y, (FenceCurbM + Fence.H) * 50.f),
                FVector(FMath::Max(8.f, FMath::Abs(Dir.X) > FMath::Abs(Dir.Y) ? Len : 8.f),
                    FMath::Max(8.f, FMath::Abs(Dir.Y) >= FMath::Abs(Dir.X) ? Len : 8.f),
                    Fence.H * 100.f),
                Fence.Colour);
            if (Mesh) YardMeshes.Add(Mesh);
        }
        RebuildYardCollision();
    }
    else if (!DefaultHomeBlocks.IsEmpty())
    {
        Blocks = DefaultHomeBlocks;
    }
}

FString FStudioScene::YardStatus() const
{
    return FString::Printf(TEXT("מחסן %.0f×%.0f×%.0f · פרגולה %.0f×%.0f×%.0f · גדר %.0f"),
        Shed.W*100, Shed.D*100, Shed.H*100, Pergola.W*100, Pergola.D*100, Pergola.H*100, Fence.H*100);
}

void FStudioScene::NudgeCamera(float Dt, float DYaw, float DTilt, float DHeight)
{
    FStudioCamera* Cam = Cameras.FindByPredicate([&](const FStudioCamera& C){ return C.Id == SelectedCamera; });
    if (!Cam) return;
    Cam->T = FMath::Clamp(Cam->T + Dt, .04f, .96f);
    Cam->Yaw = FMath::Clamp(Cam->Yaw + DYaw, -180.f, 180.f);
    Cam->Tilt = FMath::Clamp(Cam->Tilt + DTilt, 0.f, 55.f);
    Cam->Height = FMath::Clamp(Cam->Height + DHeight, 2.85f, 3.10f);
    SetCamerasVisible(true);
}

void FStudioScene::ResetCameras()
{
    for (FStudioCamera& Cam : Cameras)
    {
        Cam.T = Cam.DefaultT; Cam.Yaw = Cam.DefaultYaw; Cam.Tilt = Cam.DefaultTilt; Cam.Height = Cam.DefaultHeight;
    }
    SetCamerasVisible(bCamerasVisible);
}

static FVector CameraEye(const FStudioCamera& Cam, const FStudioCameraWall& Wall)
{
    const FVector2D Along = FMath::Lerp(Wall.A, Wall.B, Cam.T);
    const float Offset = Wall.Thickness * .5f + 9.f;
    return FVector(Along.X + Cam.Normal.X * Offset, Along.Y + Cam.Normal.Y * Offset, Cam.Height * 100.f);
}

void FStudioScene::SetCamerasVisible(bool bShow)
{
    bCamerasVisible = bShow;
    ClearCameraMeshes();
    if (!bShow || SceneId != 1) return;
    for (const FStudioCamera& Cam : Cameras)
    {
        const FStudioCameraWall* Wall = CameraWalls.FindByPredicate([&](const FStudioCameraWall& W){ return W.Id == Cam.Wall; });
        if (!Wall) continue;
        if (UProceduralMeshComponent* Mesh = SpawnBox(CameraEye(Cam, *Wall), FVector(23,11,10), Cam.Colour))
            CameraMeshes.Add(Mesh);
    }
    CameraReport = AssessCameras();
}

FString FStudioScene::AssessCameras() const
{
    int32 Visible = 0, Blocked = 0;
    FString Text = TEXT("מצלמות אבטחה · NVS8-8MB4\n");
    for (const FStudioCameraTarget& Target : CameraTargets)
    {
        bool bSeen = false;
        for (const FStudioCamera& Cam : Cameras)
        {
            const FStudioCameraWall* Wall = CameraWalls.FindByPredicate([&](const FStudioCameraWall& W){ return W.Id == Cam.Wall; });
            if (!Wall) continue;
            const FVector Eye = CameraEye(Cam, *Wall);
            const FVector Delta = Target.Point - Eye;
            const float Dist = Delta.Size();
            if (Dist > 3000.f || Dist < 1.f) continue;
            const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Delta.X, Delta.Y));
            float Diff = FMath::FindDeltaAngleDegrees(Cam.Yaw, Yaw);
            const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(-Delta.Z, Delta.Size2D()));
            if (FMath::Abs(Diff) <= 43.5f && FMath::Abs(Pitch + Cam.Tilt) <= 22.f) { bSeen = true; break; }
        }
        Visible += bSeen; Blocked += !bSeen;
        Text += FString::Printf(TEXT("%s · %s\n"), *Target.Label, bSeen ? TEXT("נראה") : TEXT("מחוץ לשדה"));
    }
    Text += FString::Printf(TEXT("נראים %d · מחוץ לשדה %d"), Visible, Blocked);
    return Text;
}

bool FStudioScene::CameraView(FVector& OutEye, FVector& OutLook) const
{
    const FStudioCamera* Cam = Cameras.FindByPredicate([&](const FStudioCamera& C){ return C.Id == SelectedCamera; });
    if (!Cam) return false;
    const FStudioCameraWall* Wall = CameraWalls.FindByPredicate([&](const FStudioCameraWall& W){ return W.Id == Cam->Wall; });
    if (!Wall) return false;
    OutEye = CameraEye(*Cam, *Wall);
    const float YawR = FMath::DegreesToRadians(Cam->Yaw);
    const float TiltR = FMath::DegreesToRadians(Cam->Tilt);
    // Source look (cos yaw, -sin tilt, sin yaw) → Unreal (-sin yaw, cos yaw, -sin tilt)
    const FVector Dir(-FMath::Sin(YawR)*FMath::Cos(TiltR), FMath::Cos(YawR)*FMath::Cos(TiltR), -FMath::Sin(TiltR));
    OutLook = OutEye + Dir * 400.f;
    return true;
}

TArray<FVector2D> FStudioScene::CameraCoverage(const FString& Id) const
{
    TArray<FVector2D> Poly;
    const FStudioCamera* Cam = Cameras.FindByPredicate([&](const FStudioCamera& C){ return C.Id == Id; });
    if (!Cam) return Poly;
    const FStudioCameraWall* Wall = CameraWalls.FindByPredicate([&](const FStudioCameraWall& W){ return W.Id == Cam->Wall; });
    if (!Wall) return Poly;
    const FVector Eye = CameraEye(*Cam, *Wall);
    Poly.Add(FVector2D(Eye.X, Eye.Y));
    for (int32 I=0; I<=12; ++I)
    {
        const float Yaw = Cam->Yaw - 43.5f + I * (87.f / 12.f);
        const float R = FMath::DegreesToRadians(Yaw);
        Poly.Add(FVector2D(Eye.X - FMath::Sin(R)*1600.f, Eye.Y + FMath::Cos(R)*1600.f));
    }
    return Poly;
}
