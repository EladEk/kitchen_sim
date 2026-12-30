#include "StudioScene.h"
#include "Components/SpotLightComponent.h"
#include "Dom/JsonObject.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace StudioReader
{
using FObject = TSharedPtr<FJsonObject>;
using FValues = TArray<TSharedPtr<FJsonValue>>;

FVector Triple(const FValues& A, int32 Start = 0)
{
    return FVector(A[Start]->AsNumber(), A[Start+1]->AsNumber(), A[Start+2]->AsNumber());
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

// Little endian records exported by scripts/unreal/geometry.mjs for Win64,
// Linux x86_64 and Android arm64. No native packing or LWC-size assumptions.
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

void FStudioScene::Clear()
{
    for (FStudioPart& Part : Parts) Part.Mesh->DestroyComponent();
    for (USpotLightComponent* Lamp : Lamps) Lamp->DestroyComponent();
    Blocks.Reset(); Parts.Reset(); Lamps.Reset(); Views.Reset(); Actions.Reset(); ActionIds.Reset();
    Paints.Reset(); Stones.Reset();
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
    SceneId = Id;
    Palette(Root, TEXT("paints"), Paints);
    Palette(Root, TEXT("stones"), Stones);
    for (const auto& Value : Root->GetArrayField(TEXT("views")))
    {
        const FObject V = Value->AsObject();
        Views.Add(FStudioView{V->GetStringField(TEXT("name")), Triple(V->GetArrayField(TEXT("eye"))),
            Triple(V->GetArrayField(TEXT("look")))});
    }
    for (const auto& Value : Root->GetArrayField(TEXT("actions")))
    {
        const FObject A = Value->AsObject();
        FStudioAction& Action = Actions.AddDefaulted_GetRef();
        Action.Id = A->GetStringField(TEXT("id"));
        Action.Label = A->GetStringField(TEXT("label"));
        for (const auto& Need : A->GetArrayField(TEXT("needs"))) Action.Dependencies.Add(Need->AsString());
        ActionIds.Add(Action.Id, Actions.Num()-1);
    }
    if (Id==1)
    {
        if (!Root->HasField(TEXT("walk"))) return false;
        const FObject Plan = Root->GetObjectField(TEXT("walk"));
        auto Rect = [](const FValues& A) {
            return FVector4(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber(),A[3]->AsNumber());
        };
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
        // Exposure is manual, so keep the local key in range with the 4 lux sun.
        Lamp->SetIntensity(bNight ? 36.f : bSunset ? 23.f : 12.f);
    }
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

// Tap only. Intersect the visual triangles after the bounds test, including
// occluders. This avoids building Chaos collision data on Android.
int32 FStudioScene::Pick(const FVector& Origin, const FVector& Direction) const
{
    int32 Target = INDEX_NONE;
    double Distance = 20000;
    for (const FStudioPart& P : Parts)
    {
        if (P.bGlass || !P.Mesh->IsVisible()) continue;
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

bool FStudioScene::CanStand(const FVector& Point) const
{
    auto Inside = [&](const FVector4& B){
        return Point.X>=B.X && Point.Y>=B.Y && Point.X<=B.Z && Point.Y<=B.W;
    };
    if (!Inside(Entry) && (!Inside(Plot) || Inside(Outside))) return false;
    for (const FStudioBlock& Block : Blocks)
    {
        if (Actions.IsValidIndex(Block.Action))
        {
            const FStudioAction& A = Actions[Block.Action];
            // The exported shutter extends as its curve approaches one.
            if (A.Id.StartsWith(TEXT("shutter:")) ? A.Amount < .1f : A.Amount > .9f) continue;
        }
        const FVector4& B = Block.Bounds;
        const double Dx = Point.X - FMath::Clamp(Point.X,B.X,B.Z);
        const double Dy = Point.Y - FMath::Clamp(Point.Y,B.Y,B.W);
        if (Dx*Dx+Dy*Dy < Radius*Radius) return false;
    }
    return true;
}

FVector FStudioScene::Walk(const FVector& From, const FVector& Step) const
{
    if (SceneId!=1 || Blocks.IsEmpty()) return From;
    FVector P = From;
    if (!CanStand(P))
    {
        // A door may have closed around the camera. Return to the nearest free side.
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
    return P;
}
