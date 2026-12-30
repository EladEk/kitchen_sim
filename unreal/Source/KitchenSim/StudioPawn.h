#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "StudioScene.h"
#include "StudioPawn.generated.h"

class UCameraComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UStaticMeshComponent;
class SWidget;

UCLASS()
class AStudioGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AStudioGameMode();
};

UCLASS()
class AStudioPawn : public APawn
{
    GENERATED_BODY()
public:
    AStudioPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<USkyLightComponent> Sky;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Dome;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkyFinish;
    FStudioScene Studio;
    TSharedPtr<SWidget> Interface;
    int32 ActiveView = 0;
    int32 Lighting = 0;
    int32 Quality = 1;
    int32 Panel = 0;
    int32 FinishGroup = 0;
    int32 ActionPage = 0;
    int32 FurnitureCategory = 0;
    int32 SelectedFurniture = INDEX_NONE;
    int32 ElevatorFloorPick = 0;
    FString NearbyLiftId;
    bool bStrip = true;
    bool bClean = false;
    bool bWalk = false;
    bool bReady = false;
    bool bShowMap = false;
    bool bFurnitureDrag = false;
    bool bShowReport = false;
    bool bPressed[2] = {false, false};
    bool bMouse = false;
    bool bDragged = false;
    FVector2D Finger[2] = {FVector2D::ZeroVector,FVector2D::ZeroVector};
    FVector2D StartPoint = FVector2D::ZeroVector;
    FVector2D Travel = FVector2D::ZeroVector;
    FVector Pivot = FVector::ZeroVector;
    FVector Destination = FVector::ZeroVector;
    FRotator Angle = FRotator::ZeroRotator;
    FRotator Aim = FRotator::ZeroRotator;
    double Range = 350;
    double Zoom = 350;
    FString Notice;
    float NoticeLeft = 0;

    void ChooseScene(int32 Id);
    void TakeView(int32 Index, bool bSnap = false);
    void GoTour(const FString& DestinationId);
    void CallElevator();
    void RideElevator(int32 Floor);
    void Illuminate();
    void Tune(int32 Index);
    void SavePreferences();
    void LoadPreferences();
    void ShowMessage(const FString& Text);
    void DrawInterface();
    void ClearInterface();
    void Back();
    void ZoomIn();
    void ZoomOut();
    void TouchDown(ETouchIndex::Type Which, FVector Position);
    void TouchDrag(ETouchIndex::Type Which, FVector Position);
    void TouchUp(ETouchIndex::Type Which, FVector Position);
    void MouseDown();
    void MouseUp();
    void MoveCamera(float DeltaSeconds);
};
