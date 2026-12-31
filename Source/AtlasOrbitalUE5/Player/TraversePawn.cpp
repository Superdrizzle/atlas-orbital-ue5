#include "TraversePawn.h"
#include "Terrain/TopoTileStreamer.h"
#include "Components/SceneComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"

ATraversePawn::ATraversePawn()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    ModelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModelMesh"));
    ModelMesh->SetupAttachment(RootComponent);
    ModelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // DEM is the ground truth
    Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
    Arm->SetupAttachment(RootComponent);
    Arm->TargetArmLength = 1200.f;
    Arm->bUsePawnControlRotation = false;
    // The arm uses absolute rotation so the camera stays level while the
    // model pitches/rolls to follow the terrain slope.
    Arm->bInheritPitch = false;
    Arm->bInheritYaw = false;
    Arm->bInheritRoll = false;
    Arm->bDoCollisionTest = false;
    Arm->SetRelativeRotation(FRotator(ArmPitch, ArmYaw, 0.f));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm);
    AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void ATraversePawn::ApplyModel(const FAtlasModel& Model)
{
    CurrentModel = Model;
    if (UStaticMesh* Mesh = Cast<UStaticMesh>(Model.MeshPath.TryLoad()))
        ModelMesh->SetStaticMesh(Mesh);
    else
        UE_LOG(LogAtlas, Warning,
            TEXT("Atlas model %s not imported yet - import %s to %s (Docs/SETUP.md)"),
            *Model.Name, *Model.GlbUrl, *Model.MeshPath.ToString());
    ModelMesh->SetRelativeScale3D(FVector(Model.Scale));
    ModelMesh->SetRelativeLocation(FVector(0, 0, Model.GroundOffsetCm));
}

void ATraversePawn::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    if (!Input) return;
    Input->BindAxis(TEXT("AtlasThrottle"), this, &ATraversePawn::OnThrottle);
    Input->BindAxis(TEXT("AtlasSteering"), this, &ATraversePawn::OnSteering);
    Input->BindAxis(TEXT("AtlasLookYaw"), this, &ATraversePawn::OnLookYaw);
    Input->BindAxis(TEXT("AtlasLookPitch"), this, &ATraversePawn::OnLookPitch);
    Input->BindAxis(TEXT("AtlasZoom"), this, &ATraversePawn::OnZoom);
}

void ATraversePawn::OnLookYaw(float V)
{
    // Rotation state is accumulated on the pawn, so sensitivity is per
    // second instead of per mouse delta and works identically for gamepad.
    ArmYaw = FRotator::NormalizeAxis(ArmYaw + V * 2.f);
    if (Arm) Arm->SetRelativeRotation(FRotator(ArmPitch, ArmYaw, 0.f));
}

void ATraversePawn::OnLookPitch(float V)
{
    ArmPitch = FMath::Clamp(ArmPitch + V * 2.f, MinPitchDeg, MaxPitchDeg);
    if (Arm) Arm->SetRelativeRotation(FRotator(ArmPitch, ArmYaw, 0.f));
}

void ATraversePawn::OnZoom(float V)
{
    if (Arm)
        Arm->TargetArmLength = FMath::Clamp(Arm->TargetArmLength - V * 100.f, 300.f, 8000.f);
}

void ATraversePawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Yaw = FRotator::NormalizeAxis(Yaw + Steering * TurnRateDegS * DeltaSeconds);
    FVector Loc = GetActorLocation();
    const FVector Forward = FRotator(0.f, Yaw, 0.f).Vector();
    Loc += Forward * (Throttle * DriveSpeedCmS * DeltaSeconds);

    // Ride the streamed DEM: height here + slope from two probe points.
    float GroundZ = 0.f;
    if (IsValid(Streamer) && Streamer->GetGroundHeightCm(FVector2D(Loc.X, Loc.Y), GroundZ))
    {
        const float Lift = CurrentModel.bCanDrive ? 0.f : HoverHeightCm;
        const float TargetZ = GroundZ + Lift;
        if (!bSnappedToGround || FMath::Abs(Loc.Z - TargetZ) > 5000.f)
        {
            // First tile loaded (or a teleport): snap instead of falling
            // from the spawn altitude for a second.
            Loc.Z = TargetZ;
            bSnappedToGround = true;
        }
        else
        {
            Loc.Z = FMath::FInterpTo(Loc.Z, TargetZ, DeltaSeconds, 10.f);
        }

        float ZAhead = GroundZ, ZSide = GroundZ;
        const FVector2D P(Loc.X, Loc.Y);
        Streamer->GetGroundHeightCm(P + FVector2D(Forward.X, Forward.Y) * 200.f, ZAhead);
        const FVector Right = FRotator(0.f, Yaw + 90.f, 0.f).Vector();
        Streamer->GetGroundHeightCm(P + FVector2D(Right.X, Right.Y) * 200.f, ZSide);

        // Positive pitch = nose up; positive roll = right side down.
        const float Pitch = FMath::Clamp(
            FMath::RadiansToDegrees(FMath::Atan2(ZAhead - GroundZ, 200.f)), -45.f, 45.f);
        const float Roll = FMath::Clamp(
            -FMath::RadiansToDegrees(FMath::Atan2(ZSide - GroundZ, 200.f)), -45.f, 45.f);
        SetActorRotation(FRotator(Pitch, Yaw, Roll));
    }
    else
    {
        SetActorRotation(FRotator(0.f, Yaw, 0.f));
    }
    SetActorLocation(Loc);
}
