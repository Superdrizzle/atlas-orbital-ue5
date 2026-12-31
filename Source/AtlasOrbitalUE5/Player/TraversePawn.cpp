#include "TraversePawn.h"
#include "Terrain/TopoTileStreamer.h"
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
        UE_LOG(LogTemp, Warning,
            TEXT("Atlas model %s not imported yet - import %s to %s (Docs/SETUP.md)"),
            *Model.Name, *Model.GlbUrl, *Model.MeshPath.ToString());
    ModelMesh->SetRelativeScale3D(FVector(Model.Scale));
    ModelMesh->SetRelativeLocation(FVector(0, 0, Model.GroundOffsetCm));
}

void ATraversePawn::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("AtlasThrottle"), this, &ATraversePawn::OnThrottle);
    Input->BindAxis(TEXT("AtlasSteering"), this, &ATraversePawn::OnSteering);
    Input->BindAxis(TEXT("AtlasLookYaw"), this, &ATraversePawn::OnLookYaw);
    Input->BindAxis(TEXT("AtlasLookPitch"), this, &ATraversePawn::OnLookPitch);
    Input->BindAxis(TEXT("AtlasZoom"), this, &ATraversePawn::OnZoom);
}
void ATraversePawn::OnLookYaw(float V)   { Arm->AddRelativeRotation(FRotator(0, V * 2.f, 0)); }
void ATraversePawn::OnLookPitch(float V) { Arm->AddRelativeRotation(FRotator(FMath::Clamp(V * 2.f, -60.f, 60.f), 0, 0)); }
void ATraversePawn::OnZoom(float V)      { Arm->TargetArmLength = FMath::Clamp(Arm->TargetArmLength - V * 100.f, 300.f, 8000.f); }

void ATraversePawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Yaw += Steering * TurnRateDegS * DeltaSeconds;
    FVector Loc = GetActorLocation();
    const FVector Forward = FRotator(0, Yaw, 0).Vector();
    Loc += Forward * Throttle * DriveSpeedCmS * DeltaSeconds;

    // Ride the streamed DEM: height here + slope from two probe points.
    float GroundZ = Loc.Z;
    if (Streamer && Streamer->GetGroundHeightCm(FVector2D(Loc.X, Loc.Y), GroundZ))
    {
        const float Lift = CurrentModel.bCanDrive ? 0.f : HoverHeightCm;
        Loc.Z = FMath::FInterpTo(Loc.Z, GroundZ + Lift, DeltaSeconds, 8.f);
        float ZAhead = GroundZ, ZSide = GroundZ;
        const FVector2D P(Loc.X, Loc.Y);
        Streamer->GetGroundHeightCm(P + FVector2D(Forward.X, Forward.Y) * 200.f, ZAhead);
        const FVector Right = FRotator(0, Yaw + 90.f, 0).Vector();
        Streamer->GetGroundHeightCm(P + FVector2D(Right.X, Right.Y) * 200.f, ZSide);
        const float Pitch = -FMath::RadiansToDegrees(FMath::Atan2(ZAhead - GroundZ, 200.f));
        const float Roll  =  FMath::RadiansToDegrees(FMath::Atan2(ZSide - GroundZ, 200.f));
        SetActorRotation(FRotator(Pitch, Yaw, Roll));
    }
    else
    {
        SetActorRotation(FRotator(0, Yaw, 0));
    }
    SetActorLocation(Loc);
}
