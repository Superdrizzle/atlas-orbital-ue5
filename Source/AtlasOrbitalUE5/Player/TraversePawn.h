#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Core/AtlasTypes.h"
#include "TraversePawn.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class ATopoTileStreamer;

/** The selected 3D model, driven over streamed topographic terrain.
 *  WASD / left stick drive, mouse / right stick orbit, wheel / triggers zoom.
 *  Ground height + slope alignment come from ATopoTileStreamer, so the
 *  model rides the real DEM as new tiles stream in under it. */
UCLASS()
class ATLASORBITALUE5_API ATraversePawn : public APawn
{
    GENERATED_BODY()
public:
    ATraversePawn();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

    UFUNCTION(BlueprintCallable) void ApplyModel(const FAtlasModel& Model);
    UFUNCTION(BlueprintCallable) void SetStreamer(ATopoTileStreamer* In) { Streamer = In; }

    UPROPERTY(EditAnywhere, Category="Atlas|Drive") float DriveSpeedCmS = 800.f;   // 8 m/s
    UPROPERTY(EditAnywhere, Category="Atlas|Drive") float TurnRateDegS = 60.f;
    UPROPERTY(EditAnywhere, Category="Atlas|Drive") float HoverHeightCm = 300.f;  // non-driving craft
    UPROPERTY(EditAnywhere, Category="Atlas|Camera") float MinPitchDeg = -80.f;
    UPROPERTY(EditAnywhere, Category="Atlas|Camera") float MaxPitchDeg = 10.f;

private:
    UPROPERTY() UStaticMeshComponent* ModelMesh = nullptr;
    UPROPERTY() USpringArmComponent* Arm = nullptr;
    UPROPERTY() UCameraComponent* Camera = nullptr;
    UPROPERTY() ATopoTileStreamer* Streamer = nullptr;
    FAtlasModel CurrentModel;
    float Throttle = 0.f, Steering = 0.f, Yaw = 0.f;
    float ArmYaw = 0.f, ArmPitch = -30.f;
    bool bSnappedToGround = false;

    void OnThrottle(float V) { Throttle = V; }
    void OnSteering(float V) { Steering = V; }
    void OnLookYaw(float V);
    void OnLookPitch(float V);
    void OnZoom(float V);
};
