#include "TraverseGameMode.h"
#include "AtlasGameInstance.h"
#include "Terrain/TopoTileStreamer.h"
#include "Player/TraversePawn.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "EngineUtils.h"

ATraverseGameMode::ATraverseGameMode()
{
    DefaultPawnClass = ATraversePawn::StaticClass();
}

void ATraverseGameMode::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();
    if (!World) return;

    UAtlasGameInstance* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    if (!GI)
    {
        UE_LOG(LogAtlas, Error, TEXT("Atlas Traverse: GameInstance is not UAtlasGameInstance (check GameInstanceClass in DefaultEngine.ini)"));
        return;
    }
    // If TraverseMap was opened directly (or a previous selection is stale),
    // fall back to the first valid world/location/model instead of failing.
    GI->EnsureSelectionIsValid();
    const FAtlasWorld* W = GI->FindWorld(GI->SelectedWorldId);
    const FAtlasLocation* L = GI->FindLocation(GI->SelectedWorldId, GI->SelectedLocationId);
    const FAtlasModel* M = GI->FindModel(GI->SelectedModelId);
    if (!W || !L || !M)
    {
        UE_LOG(LogAtlas, Error,
            TEXT("Atlas Traverse: incomplete selection (world='%s' location='%s' model='%s'). Pick world/location/model on SelectMap or check Content/Data/worlds.json + models.json."),
            *GI->SelectedWorldId, *GI->SelectedLocationId, *GI->SelectedModelId);
        return;
    }

    if (AWorldSettings* Settings = World->GetWorldSettings())
    {
        Settings->GlobalGravityZ = -FMath::Abs(W->Gravity);
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ATopoTileStreamer* Streamer = World->SpawnActor<ATopoTileStreamer>(
        ATopoTileStreamer::StaticClass(), FTransform::Identity, SpawnParams);
    if (Streamer) Streamer->Configure(*W, L->Latitude, L->Longitude);
    else UE_LOG(LogAtlas, Error, TEXT("Atlas Traverse: failed to spawn terrain streamer"));

    APlayerController* PC = World->GetFirstPlayerController();
    ATraversePawn* Pawn = PC ? Cast<ATraversePawn>(PC->GetPawn()) : nullptr;
    if (!Pawn)
    {
        // No PlayerStart in the map (the usual case for TraverseMap): spawn
        // the pawn ourselves at the origin.
        Pawn = World->SpawnActor<ATraversePawn>(
            ATraversePawn::StaticClass(), FTransform::Identity, SpawnParams);
    }
    if (Pawn)
    {
        Pawn->SetStreamer(Streamer);
        Pawn->ApplyModel(*M);
        // Spawn above datum; Tick settles the model onto the DEM the moment
        // tile (0,0) streams in (fetch_dem_tiles.py centres tile 0,0 here).
        Pawn->SetActorLocation(FVector(0.0, 0.0, 50000.0));
        if (PC)
        {
            PC->Possess(Pawn);
            PC->SetViewTargetWithBlend(Pawn, 0.f);
        }
    }
    else
    {
        UE_LOG(LogAtlas, Error, TEXT("Atlas Traverse: failed to spawn ATraversePawn"));
    }

    // Spawn a movable sun only if the map has none, so maps with authored
    // lighting keep their own setup.
    bool bHasDirectionalLight = false;
    for (TActorIterator<ADirectionalLight> It(World); It; ++It)
    {
        bHasDirectionalLight = true;
        break;
    }
    if (!bHasDirectionalLight)
    {
        const FRotator SunRot(-45.f, 35.f, 0.f);
        ADirectionalLight* Sun = World->SpawnActorDeferred<ADirectionalLight>(
            ADirectionalLight::StaticClass(), FTransform(SunRot, FVector::ZeroVector),
            nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (Sun)
        {
            if (ULightComponent* LC = Sun->GetLightComponent())
            {
                LC->SetMobility(EComponentMobility::Movable);
                if (UDirectionalLightComponent* Dir = Cast<UDirectionalLightComponent>(LC))
                {
                    Dir->SetIntensity(8.f);
                    Dir->SetLightColor(FLinearColor(1.f, 0.96f, 0.9f));
                }
            }
            Sun->FinishSpawning(FTransform(SunRot, FVector::ZeroVector));
        }
    }
}
