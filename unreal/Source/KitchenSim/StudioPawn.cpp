#include "StudioPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Internationalization/Internationalization.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"
#include "UObject/ConstructorHelpers.h"

AStudioGameMode::AStudioGameMode()
{
    DefaultPawnClass = AStudioPawn::StaticClass();
}

AStudioPawn::AStudioPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("StudioRoot")));
    Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    Lens->SetFieldOfView(74);
    Lens->bUsePawnControlRotation = false;
    Lens->PostProcessBlendWeight = 1.f;
    auto& PP = Lens->PostProcessSettings;
    PP.bOverride_AutoExposureMethod = true;
    PP.AutoExposureMethod = AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    PP.AutoExposureApplyPhysicalCameraExposure = false;
    PP.bOverride_AutoExposureBias = true;
    PP.bOverride_BloomIntensity = true;
    PP.bOverride_VignetteIntensity = true;
    PP.VignetteIntensity = .22f;
    PP.bOverride_AmbientOcclusionIntensity = true;
    PP.bOverride_AmbientOcclusionRadius = true;
    // Short radius — baked vertex AO already covers cabinet contact shadows.
    PP.AmbientOcclusionRadius = 14.f;

    Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("WindowKey"));
    Sun->SetupAttachment(GetRootComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetCastShadows(true);
    Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("RoomReflections"));
    Sky->SetupAttachment(GetRootComponent());
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SourceType = SLS_SpecifiedCubemap;
    Sky->bLowerHemisphereIsBlack = false;
    Dome = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkyDome"));
    Dome->SetupAttachment(GetRootComponent());
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Dome->SetStaticMesh(Sphere.Object);
    Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Dome->SetCastShadow(false);
    Dome->SetRelativeScale3D(FVector(800));
}

void AStudioPawn::BeginPlay()
{
    Super::BeginPlay();
    SetActorTransform(FTransform::Identity);
    // UI strings are Hebrew; culture drives Slate RTL flow and shaping.
    FInternationalization::Get().SetCurrentCulture(TEXT("he"));
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = true;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        PC->SetViewTarget(this);
    }
    UTextureCube* Probe = LoadObject<UTextureCube>(nullptr,TEXT("/Game/StudioGenerated/RoomProbe.RoomProbe"));
    UMaterialInterface* Horizon = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/StudioGenerated/M_sky.M_sky"));
    if (!Probe || !Horizon) { DrawInterface(); return; }
    Sky->SetCubemap(Probe);
    SkyFinish = UMaterialInstanceDynamic::Create(Horizon,Dome);
    Dome->SetMaterial(0,SkyFinish);
    LoadPreferences();
    ChooseScene(0);
}

void AStudioPawn::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ClearInterface();
    Studio.Clear();
    Super::EndPlay(EndPlayReason);
}

void AStudioPawn::ChooseScene(int32 Id)
{
    bReady = SkyFinish && Studio.Load(this,Id);
    if (bReady)
    {
        Panel = 0; ActionPage = 0; SelectedFurniture = INDEX_NONE; NearbyLiftId.Empty();
        bPressed[0] = bPressed[1] = bMouse = false; bShowMap = false; bShowReport = false;
        bFurnitureDrag = false;
        Studio.bFurnitureEdit = false;
        TakeView(0,true);
        Illuminate();
        Tune(Quality);
        ShowMessage(Id == 2 ? TEXT("סיור במתחם  •  בחרו דירה או קומה") :
            TEXT("נגיעה לפתיחה  •  גרירה לסיבוב  •  צביטה לקירוב"));
    }
    DrawInterface();
}

void AStudioPawn::GoTour(const FString& DestinationId)
{
    FVector Eye, Look;
    if (!Studio.GoToDestination(DestinationId, Eye, Look))
    {
        ShowMessage(TEXT("לא נמצא יעד לסיור"));
        return;
    }
    bWalk = true;
    Destination = Eye;
    Aim = (Look - Eye).Rotation();
    Zoom = 0;
    Pivot = Destination; Angle = Aim; Range = 0;
    MoveCamera(0);
    Panel = 0;
    ShowMessage(TEXT("צד שמאל לתנועה  •  צד ימין למבט  •  מעלית כשמתקרבים"));
    DrawInterface();
}

void AStudioPawn::CallElevator()
{
    FStudioLift Lift;
    if (!Studio.NearbyLift(Destination, Lift))
    {
        ShowMessage(TEXT("התקרבו לדלת המעלית"));
        return;
    }
    NearbyLiftId = Lift.Id;
    ElevatorFloorPick = Studio.TourFloor;
    Panel = 7;
    ShowMessage(TEXT("בחרו קומה לנסיעה במעלית"));
    DrawInterface();
}

void AStudioPawn::RideElevator(int32 Floor)
{
    FVector Eye, Look;
    if (!Studio.RideElevator(NearbyLiftId, Floor, Eye, Look))
    {
        ShowMessage(TEXT("לא ניתן לנסוע לקומה זו"));
        return;
    }
    bWalk = true;
    Destination = Eye;
    Aim = (Look - Eye).Rotation();
    Zoom = 0;
    Pivot = Destination; Angle = Aim; Range = 0;
    MoveCamera(0);
    Panel = 0;
    ShowMessage(FString::Printf(TEXT("קומה %d"), Floor));
    DrawInterface();
}

void AStudioPawn::Illuminate()
{
    const bool bNight = Lighting==2, bSunset = Lighting==1;
    const bool bSolar = Studio.SceneId!=2 && Lighting==0;
    if (bSolar)
    {
        FRotator AimSun;
        float Intensity=4.2f, SkyLight=1.42f;
        Studio.SolarAim(AimSun, Intensity, SkyLight);
        Sun->SetRelativeRotation(AimSun);
        Sun->SetIntensity(Intensity);
        Sky->SetIntensity(SkyLight);
    }
    else
    {
        Sun->SetRelativeRotation(FRotator(bNight ? -36 : bSunset ? -16 : -49, bSunset ? 138 : 153,0));
        Sun->SetIntensity(bNight ? .11f : bSunset ? 5.1f : 4.2f);
        Sky->SetIntensity(bNight ? .31f : bSunset ? .86f : 1.42f);
    }
    Sun->SetLightColor(bNight ? FLinearColor(.28,.39,.67) : bSunset ?
        FLinearColor(1,.59,.32) : FLinearColor(1,.94,.85));
    Sky->SetLightColor(bNight ? FLinearColor(.62,.72,1) : bSunset ?
        FLinearColor(1,.83,.7) : FLinearColor(1,.98,.94));
    SkyFinish->SetVectorParameterValue(TEXT("Horizon"),bNight ? FLinearColor(.022,.041,.083) :
        bSunset ? FLinearColor(2.6,1.04,.48) : FLinearColor(1.44,1.57,1.65));
    SkyFinish->SetVectorParameterValue(TEXT("Zenith"),bNight ? FLinearColor(.003,.008,.019) :
        bSunset ? FLinearColor(.24,.31,.58) : FLinearColor(.28,.56,1.18));
    Lens->PostProcessSettings.AutoExposureBias = bNight ? .35f : bSunset ? -.32f : -.52f;
    if (!Studio.ApplyFinishes(Lighting,bStrip)) bReady = false;
}

void AStudioPawn::Tune(int32 Index)
{
    Quality = FMath::Clamp(Index,0,2);
    Sun->SetDynamicShadowCascades(Quality == 0 ? 1 : 2);
    Sun->SetDynamicShadowDistanceMovableLight(Studio.SceneId==2 ? 11000.f : Studio.SceneId==1 ? 2700.f : 1050.f);
    for (int32 I=0; I<Studio.Lamps.Num(); ++I)
        Studio.Lamps[I]->SetCastShadows(Quality==2 && I<2);
    auto& PP = Lens->PostProcessSettings;
    PP.BloomIntensity = Quality==0 ? 0.f : .22f;
    // Keep mobile SSAO light so it does not re-smudge the white cabinets.
    PP.AmbientOcclusionIntensity = Quality==0 ? 0.f : Quality==1 ? .18f : .28f;
    auto Set = [](const TCHAR* Name, int32 Value)
    {
        if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
            CVar->Set(Value,ECVF_SetByGameOverride);
    };
    Set(TEXT("r.ScreenPercentage"),Quality==0 ? 70 : Quality==1 ? 86 : 100);
    Set(TEXT("r.Mobile.AmbientOcclusionQuality"),Quality);
    Set(TEXT("r.MaxAnisotropy"),Quality==2 ? 8 : 4);
    Set(TEXT("r.Shadow.MaxCSMResolution"),Quality==0 ? 512 : Quality==1 ? 1024 : 2048);
    Set(TEXT("t.MaxFPS"),Quality==0 ? 30 : 60);
}

void AStudioPawn::LoadPreferences()
{
    auto Read = [](const TCHAR* Name,int32 Fallback,int32 Max)
    {
        int32 Value=Fallback;
        GConfig->GetInt(TEXT("KitchenSim"),Name,Value,GGameUserSettingsIni);
        return FMath::Clamp(Value,0,Max);
    };
    Studio.Lower=Read(TEXT("Lower"),0,5);
    Studio.Upper=Read(TEXT("Upper"),0,5);
    Studio.Stone=Read(TEXT("Stone"),0,2);
    Lighting=Read(TEXT("Light"),0,2);
    Quality=Read(TEXT("Quality"),1,2);
    Studio.bDecor=Read(TEXT("Decor"),1,1)!=0;
    bStrip=Read(TEXT("Strip"),1,1)!=0;
}

void AStudioPawn::SavePreferences()
{
    auto Write = [](const TCHAR* Name,int32 Value)
    {
        GConfig->SetInt(TEXT("KitchenSim"),Name,Value,GGameUserSettingsIni);
    };
    Write(TEXT("Lower"),Studio.Lower);
    Write(TEXT("Upper"),Studio.Upper);
    Write(TEXT("Stone"),Studio.Stone);
    Write(TEXT("Light"),Lighting);
    Write(TEXT("Quality"),Quality);
    Write(TEXT("Decor"),Studio.bDecor?1:0);
    Write(TEXT("Strip"),bStrip?1:0);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void AStudioPawn::ShowMessage(const FString& Text)
{
    Notice = Text; NoticeLeft = 3.5f;
}

void AStudioPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bReady) return;
    if (NoticeLeft>0 && (NoticeLeft-=DeltaSeconds)<=0) Notice.Empty();
    if (bMouse)
    {
        float X,Y;
        APlayerController* PC = Cast<APlayerController>(GetController());
        if (PC && PC->GetMousePosition(X,Y)) TouchDrag(ETouchIndex::Touch1,FVector(X,Y,0));
    }
    Studio.Advance(FMath::Min(.09f,DeltaSeconds));
    MoveCamera(DeltaSeconds);
}
