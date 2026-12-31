#include "TraverseGameMode.h"
#include "AtlasGameInstance.h"
#include "Terrain/TopoTileStreamer.h"
#include "Player/TraversePawn.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"

ATraverseGameMode::ATraverseGameMode()
{
    DefaultPawnClass = ATraversePawn::StaticClass();
}

void ATraverseGameMode::BeginPlay()
{
    Super::BeginPlay();
    auto* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    const FAtlasWorld* W = GI->FindWorld(GI->SelectedWorldId);
    const FAtlasLocation* L = GI->FindLocation(GI->SelectedWorldId, GI->SelectedLocationId);
    const FAtlasModel* M = GI->FindModel(GI->SelectedModelId);
    if (!W || !L || !M)
    {
        UE_LOG(LogTemp, Error, TEXT("Atlas Traverse: incomplete selection"));
        return;
    }
    GetWorld()->GetWorldSettings()->GlobalGravityZ = -W->Gravity;

    ATopoTileStreamer* Streamer = GetWorld()->SpawnActor<ATopoTileStreamer>();
    Streamer->Configure(*W, L->Latitude, L->Longitude);

    ATraversePawn* Pawn = Cast<ATraversePawn>(GetWorld()->GetFirstPlayerController()->GetPawn());
    if (!Pawn)
        Pawn = GetWorld()->SpawnActor<ATraversePawn>(FVector::ZeroVector, FRotator::ZeroRotator);
    Pawn->SetStreamer(Streamer);
    Pawn->ApplyModel(*M);
    // Spawn above datum; Tick settles the model onto the DEM once tile (0,0)
    // streams in. (fetch_dem_tiles.py centres tile 0,0 on the location.)
    Pawn->SetActorLocation(FVector(0, 0, 50000.f));
    GetWorld()->GetFirstPlayerController()->Possess(Pawn);

    if (!GetWorld()->SpawnActor<ADirectionalLight>())
        UE_LOG(LogTemp, Warning, TEXT("Atlas: add a DirectionalLight/SkyAtmosphere to TraverseMap"));
}
