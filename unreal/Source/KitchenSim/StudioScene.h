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
    bool bWalk = false;
    FString Destination;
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
    float MinY = -1e6f;
    float MaxY = 1e6f;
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
    bool bShell = false;
    int32 Storey = -1;
    FString AppliedFamily;
};

struct FStudioDistrictBuilding
{
    FString Id;
    FVector Offset = FVector::ZeroVector;
    float Yaw = 0;
    bool bPrimary = false;
    bool bMirror = false;
    FVector4 Footprint = FVector4(0,0,0,0);
};

struct FStudioLift
{
    FString Id;
    FVector Door = FVector::ZeroVector;
    FVector Eye = FVector::ZeroVector;
    FVector Look = FVector::ZeroVector;
    float CallRadius = 205;
};

struct FStudioUnit
{
    int32 Number = 0;
    FString Destination;
    bool bDuplex = false;
    FVector Eye = FVector::ZeroVector;
    FVector Look = FVector::ZeroVector;
    FVector4 Bounds = FVector4(0,0,0,0);
    TArray<FVector2D> Polygon;
};

struct FStudioFloor
{
    int32 Level = 0;
    FString Label;
    float Elevation = 0;
    TArray<FStudioBlock> Blocks;
    TArray<FVector4> Domains;
    TArray<FStudioLift> Lifts;
    TArray<FStudioUnit> Units;
};

struct FStudioDestination
{
    FString Id;
    FString Label;
    int32 Floor = 0;
    int32 Unit = INDEX_NONE;
    FVector Eye = FVector::ZeroVector;
    FVector Look = FVector::ZeroVector;
};

struct FStudioFurnitureKind
{
    FString Id;
    FString Label;
    FString Category;
    FVector SizeCm = FVector(100,60,80);
    float BaseCm = 0;
    float MinDepthCm = 20;
};

struct FStudioFurnitureItem
{
    FString Id;
    FString Kind;
    FVector Position = FVector::ZeroVector; // plan XY cm, Z = feet
    float YawDegrees = 0;
    float W = 100, D = 60, H = 80;
    UProceduralMeshComponent* Mesh = nullptr;
    UMaterialInstanceDynamic* Finish = nullptr;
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
    TArray<FStudioDistrictBuilding> District;
    TArray<FStudioFloor> Floors;
    TArray<FStudioDestination> Destinations;
    TArray<FStudioFurnitureKind> FurnitureCatalog;
    TArray<FStudioFurnitureItem> Furniture;
    TArray<FString> FurnitureCategories;
    TArray<FString> FurnitureCategoryLabels;
    FString DefaultDestination;
    int32 SceneId = 0;
    int32 TourFloor = 0;
    int32 ActiveUnit = INDEX_NONE;
    FString ActiveDestination;
    bool bDecor = true;
    bool bTourWalk = false;
    bool bFurnitureEdit = false;
    int32 Lower = 0, Upper = 0, Stone = 0;
    float StoreyCm = 310;
    float EyeHeightCm = 162;
    float TourRadius = 17;

    bool Load(AActor* Owner, int32 Id);
    void Clear();
    bool ApplyFinishes(int32 Lighting, bool bStrip);
    int32 Pick(const FVector& Origin, const FVector& Direction) const;
    void Advance(float Delta);
    FString Toggle(int32 Index);
    void CloseAll();
    FVector Walk(const FVector& From, const FVector& Step) const;
    void SetTourFloor(int32 Floor);
    bool GoToDestination(const FString& Id, FVector& OutEye, FVector& OutLook);
    bool NearbyLift(const FVector& Eye, FStudioLift& Out) const;
    bool RideElevator(const FString& LiftId, int32 Floor, FVector& OutEye, FVector& OutLook);
    void RefreshFloorVisibility();
    bool LoadFurnitureCatalog();
    bool LoadFurnitureLayout(const FString& ScopeKey);
    bool SaveFurnitureLayout(const FString& ScopeKey) const;
    FString AddFurniture(AActor* Owner, const FString& KindId, const FVector& At);
    void RemoveFurniture(int32 Index);
    void MoveFurniture(int32 Index, const FVector& At, float YawDegrees);
    int32 PickFurniture(const FVector& Origin, const FVector& Direction) const;
    FString FurnitureScopeKey() const;

private:
    TArray<FStudioBlock> Blocks;
    TArray<FStudioPart> ShellTemplates;
    TArray<UProceduralMeshComponent*> DistrictShells;
    FVector4 Plot, Entry, Outside;
    double Radius = 17;
    AActor* Host = nullptr;

    bool CanStand(const FVector& Point) const;
    bool CanStandTour(const FVector& Point) const;
    void SetTarget(int32 Index, bool bOpen);
    bool LoadTour(const TSharedPtr<FJsonObject>& Root);
    void SpawnDistrictShells();
    void ClearFurnitureMeshes();
    void RebuildFurnitureMesh(FStudioFurnitureItem& Item);
    const FStudioFloor* CurrentFloor() const;
};
