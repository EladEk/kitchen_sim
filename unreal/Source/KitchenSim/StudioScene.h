#pragma once
#include "CoreMinimal.h"

class AActor;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USpotLightComponent;

struct FStudioView
{
    FString Label;
    FVector Eye;
    FVector Look;
};

struct FStudioAction
{
    FString Id;
    FString Label;
    TArray<FString> Dependencies;
    float Amount = 0;
    bool bOpen = false;
};

struct FStudioFinish
{
    FString Label;
    FLinearColor Tint;
    bool bWood = false;
};

struct FStudioBlock
{
    FVector4 Bounds;
    int32 Action = INDEX_NONE;
};

struct FStudioPart
{
    UProceduralMeshComponent* Mesh = nullptr;
    UMaterialInstanceDynamic* Finish = nullptr;
    FString Role, Family, Glow;
    FLinearColor Colour;
    FTransform Closed, Open;
    int32 Action = INDEX_NONE;
    float Roughness = 0.5f;
    float Metallic = 0.f;
    bool bGlass = false;
    bool bDressing = false;
    FString AppliedFamily;
};

// All components are instance components owned by the pawn. Each component
// retains its current dynamic material. No UObject lives solely in this struct.
class FStudioScene
{
public:
    TArray<FStudioView> Views;
    TArray<FStudioFinish> Paints, Stones;
    TArray<FStudioAction> Actions;
    TArray<FStudioPart> Parts;
    TArray<USpotLightComponent*> Lamps;
    TMap<FString,int32> ActionIds;
    int32 SceneId = 0;
    bool bDecor = true;
    int32 Lower = 0, Upper = 0, Stone = 0;

    bool Load(AActor* Owner, int32 Id);
    void Clear();
    bool ApplyFinishes(int32 Lighting, bool bStrip);
    int32 Pick(const FVector& Origin, const FVector& Direction) const;
    void Advance(float Delta);
    FString Toggle(int32 Index);
    void CloseAll();
    FVector Walk(const FVector& From, const FVector& Step) const;

private:
    TArray<FStudioBlock> Blocks;
    FVector4 Plot, Entry, Outside;
    double Radius = 17;
    bool CanStand(const FVector& Point) const;
    void SetTarget(int32 Index, bool bOpen);
};
