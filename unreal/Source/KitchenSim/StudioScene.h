#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

class AActor;
class UMaterialInstanceDynamic;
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
    FString Yard;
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
    FString Yard;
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

struct FStudioDuplexStair
{
    int32 Unit = 32;
    int32 EntryFloor = 5;
    int32 UpperFloor = 6;
    FVector4 LongFlight = FVector4(0,0,0,0);
    FVector4 ShortFlight = FVector4(0,0,0,0);
    FVector4 CornerLanding = FVector4(0,0,0,0);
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
    bool bStair = false;
    FVector4 StairRect = FVector4(0,0,0,0);
    bool bDuplex = false;
    FStudioDuplexStair Duplex;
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

struct FStudioFurniturePart
{
    FString Family;
    FLinearColor Colour = FLinearColor(.72f,.62f,.48f);
    float Roughness = .55f;
    float Metallic = 0.f;
    FProcMeshSection Section;
};

struct FStudioFurnitureModel
{
    TArray<FStudioFurniturePart> Parts;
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

struct FStudioYardItem
{
    float X = 0, Z = 0, W = 2, D = 3, H = 2.2f;
    FLinearColor Colour = FLinearColor(.41f,.43f,.43f);
};

struct FStudioYardRun
{
    FString Id, Label;
    FVector2D A = FVector2D::ZeroVector, B = FVector2D::ZeroVector;
};

struct FStudioCamera
{
    FString Id, Label, Wall;
    FLinearColor Colour = FLinearColor::White;
    FVector2D Normal = FVector2D(-1,0);
    float T = .5f, Yaw = 0, Tilt = 20, Height = 2.97f;
    float DefaultT = .5f, DefaultYaw = 0, DefaultTilt = 20, DefaultHeight = 2.97f;
};

struct FStudioCameraWall
{
    FString Id;
    FVector2D A = FVector2D::ZeroVector, B = FVector2D::ZeroVector;
    float Thickness = 10;
};

struct FStudioCameraTarget
{
    FString Id, Label;
    FVector Point = FVector::ZeroVector;
};

struct FStudioSheetUnit
{
    FString Id, Label;
    float X = 0, Z = 0, W = 0, H = 0, D = 0;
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
    TArray<FStudioYardRun> FenceRuns;
    TArray<FVector2D> YardPlot, YardHouse;
    TArray<FVector4> YardAc;
    TArray<FStudioCamera> Cameras;
    TArray<FStudioCameraWall> CameraWalls;
    TArray<FStudioCameraTarget> CameraTargets;
    TArray<FStudioSheetUnit> SheetLong, SheetShort, SheetUppers, SheetIsland;
    TArray<UProceduralMeshComponent*> YardMeshes;
    TArray<UProceduralMeshComponent*> CameraMeshes;
    FStudioYardItem Shed, Pergola, Fence, DefaultShed, DefaultPergola, DefaultFence;
    FVector4 YardGarden, YardChamber, YardSafeWindow, YardPorch, YardCourt, YardKitchen;
    float ShedWallM = .06f, ShedDoorWidthM = .9f, FenceCurbM = .3f;
    FString SelectedYard = TEXT("shed");
    FString YardError;
    FString SelectedCamera = TEXT("C1");
    FString CameraReport;
    bool bYardEdited = false;
    bool bCamerasVisible = false;
    int32 KitchenSheet = 0;
    float SheetLongMm = 5550, SheetShortMm = 3336, SheetHeightMm = 2700;
    float SheetIslandX = 0, SheetIslandZ = 0, SheetIslandW = 2440, SheetIslandD = 900;
    float TourFeetCm = 0;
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
    FVector Walk(const FVector& From, const FVector& Step);
    void SetTourFloor(int32 Floor);
    bool GoToDestination(const FString& Id, FVector& OutEye, FVector& OutLook);
    bool NearbyLift(const FVector& Eye, FStudioLift& Out) const;
    bool RideElevator(const FString& LiftId, int32 Floor, FVector& OutEye, FVector& OutLook);
    void RefreshFloorVisibility();
    bool LoadFurnitureCatalog();
    bool LoadFurnitureLibrary();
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
    FString ChangeYard(const FString& Id, float Dx, float Dz, float Dw, float Dd, float Dh);
    void ResetYard(const FString& Id);
    void ApplyYard();
    FString YardStatus() const;
    void NudgeCamera(float Dt, float DYaw, float DTilt, float DHeight);
    void ResetCameras();
    void SetCamerasVisible(bool bShow);
    FString AssessCameras() const;
    bool CameraView(FVector& OutEye, FVector& OutLook) const;
    TArray<FVector2D> CameraCoverage(const FString& Id) const;
    FStudioYardItem CurrentYardItem() const;
    TArray<FStudioNamedLayout> PersonalVariants;

private:
    TArray<FStudioBlock> Blocks;
    TArray<FStudioBlock> DefaultHomeBlocks;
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
    bool BuildLibraryFurnitureMesh(FStudioFurnitureItem& Item);
    void BuildDimensionedFurnitureMesh(FStudioFurnitureItem& Item);
    void AddFurnitureBox(UProceduralMeshComponent* Mesh, int32 Section,
        const FVector& Centre, const FVector& Size, const FLinearColor& Tint,
        const FString& Family, float Rough, float Metal);
    const FStudioFloor* CurrentFloor() const;
    TMap<FString, FStudioFurnitureModel> FurnitureModels;
    TMap<FString, FString> FurnitureModelMap;
    TArray<TArray<FStudioFurnitureItem>> UndoStack, RedoStack;
    void ClearOverlays();
    TArray<FStudioFurnitureItem> SnapshotFurniture() const;
    void RestoreFurniture(const TArray<FStudioFurnitureItem>& Items);
    void ClearYardMeshes();
    void ClearCameraMeshes();
    UProceduralMeshComponent* SpawnBox(const FVector& Centre, const FVector& Size, const FLinearColor& Tint);
    bool LoadStudioExtras(const TSharedPtr<FJsonObject>& Root);
    void ReadFloorStairs(const TSharedPtr<FJsonObject>& FloorJson, FStudioFloor& Floor);
    bool ApplyTourHeight(FVector& Eye);
    FString YardEditError(const FString& Id, const FStudioYardItem& Item) const;
    void RebuildYardCollision();
    FVector SourceToUnreal(float X, float Z, float Y = 0) const;
    FVector2D UnrealToSource(const FVector& Eye) const;
    bool ContainsRect(const FVector4& Rect, const FVector& Point, float Pad = 0) const;
};
