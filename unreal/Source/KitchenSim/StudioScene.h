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
    bool bDefaultOpen = false;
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

struct FStudioMapDoor
{
    FString Id;
    bool bDefaultOpen = true;
    TArray<FVector2D> Closed;
    TArray<FVector2D> Open;
};

struct FStudioFloorMap
{
    TArray<TArray<FVector2D>> Walls;
    TArray<FStudioMapDoor> Doors;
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
    FStudioFloorMap Map;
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

struct FStudioOverlay
{
    FString Id, Label, Kind, Layer, Room;
    FVector Position = FVector::ZeroVector;
    bool bMep = false;
    UProceduralMeshComponent* Mesh = nullptr;
};

struct FStudioNamedLayout
{
    FString Title;
    FString Scope;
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
    TArray<FStudioOverlay> Overlays;
    TArray<FStudioFinish> WallFinishes, FloorFinishes;
    TArray<FStudioNamedLayout> SavedLayouts;
    TArray<FString> Rooms;
    FString DefaultDestination;
    FString LayoutShelfNote;
    FString SolarDate = TEXT("2026-05-15");
    int32 SolarMinutes = 720;
    int32 WallFinish = 0, FloorFinish = 0;
    bool bElectrical = false, bWater = false, bLighting = false, bMep = false;
    bool bFurnitureSnap = true;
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
    void OpenDefaultDoors();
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
    void MoveFurniture(int32 Index, const FVector& At, float YawDegrees, bool bRecord = true);
    int32 PickFurniture(const FVector& Origin, const FVector& Direction) const;
    FString FurnitureScopeKey() const;
    FVector SnapFurniture(const FVector& At) const;
    FString PlacementHint(int32 Index) const;
    void ResizeFurniture(int32 Index, float Dw, float Dd, float Dh);
    void DuplicateFurniture(int32 Index);
    void PushHistory();
    bool UndoFurniture();
    bool RedoFurniture();
    void RefreshNamedLayouts();
    bool SaveNamedLayout(const FString& Title);
    bool LoadNamedLayout(int32 Index);
    bool ExportLayoutFile() const;
    bool ImportLayoutFile();
    bool LoadStudio();
    void ApplyHomeFinishes();
    void SetOverlayVisible();
    FString PlanningReport() const;
    FString CapturePhoto();
    bool SolarAim(FRotator& OutSun, float& OutIntensity, float& OutSky) const;
    bool SavePersonalVariant(const FString& Title);
    bool LoadPersonalVariant(int32 Index);
    TArray<FStudioNamedLayout> PersonalVariants;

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
    TArray<TArray<FStudioFurnitureItem>> UndoStack, RedoStack;
    void ClearOverlays();
    TArray<FStudioFurnitureItem> SnapshotFurniture() const;
    void RestoreFurniture(const TArray<FStudioFurnitureItem>& Items);
};
