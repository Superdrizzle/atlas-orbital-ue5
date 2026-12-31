#include "TopoTileStreamer.h"
#include "ProceduralMeshComponent.h"
#include "Async/Async.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

ATopoTileStreamer::ATopoTileStreamer()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ATopoTileStreamer::Configure(const FAtlasWorld& InWorld, double InLat, double InLon)
{
    World = InWorld; OriginLat = InLat; OriginLon = InLon;
    // Tile edge: (TileSize-1) samples * DEM resolution, metres -> cm.
    TileWorldCm = (TileSize - 1) * World.MetersPerPixel * 100.f;
    CentreTile = FIntPoint(INT32_MAX, INT32_MAX); // force first stream
}

FIntPoint ATopoTileStreamer::WorldXYToTile(FVector2D XY) const
{
    return FIntPoint(FMath::FloorToInt(XY.X / TileWorldCm),
                     FMath::FloorToInt(XY.Y / TileWorldCm));
}

FString ATopoTileStreamer::TilePath(FIntPoint Key) const
{
    // fetch_dem_tiles.py writes tiles relative to the location origin, so
    // (0,0) is the tile containing the selected location.
    return FPaths::ProjectDir() / World.DemTileRoot /
        FString::Printf(TEXT("%d_%d.f32"), Key.X, Key.Y);
}

void ATopoTileStreamer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!Pawn || TileWorldCm <= 0.f) return;
    const FVector P = Pawn->GetActorLocation();
    const FIntPoint Centre = WorldXYToTile(FVector2D(P.X, P.Y));
    if (Centre != CentreTile)
    {
        CentreTile = Centre;
        EnsureTilesAround(Centre);   // stream in ahead, drop tiles behind
    }
}

void ATopoTileStreamer::EnsureTilesAround(FIntPoint Centre)
{
    TSet<FIntPoint> Wanted;
    for (int32 Y = -ViewRadiusTiles; Y <= ViewRadiusTiles; ++Y)
        for (int32 X = -ViewRadiusTiles; X <= ViewRadiusTiles; ++X)
        {
            FIntPoint Key = Centre + FIntPoint(X, Y);
            Wanted.Add(Key);
            if (!Tiles.Contains(Key)) LoadTileAsync(Key);
        }
    for (auto It = Tiles.CreateIterator(); It; ++It)
        if (!Wanted.Contains(It.Key()))
        {
            if (It.Value().Mesh) It.Value().Mesh->DestroyComponent();
            It.RemoveCurrent();
        }
}

void ATopoTileStreamer::LoadTileAsync(FIntPoint Key)
{
    FTile& Tile = Tiles.Add(Key);
    Tile.Key = Key;
    const FString Path = TilePath(Key);
    const int32 Expected = TileSize * TileSize;
    // Disk IO off the game thread; mesh build back on it.
    Async(EAsyncExecution::ThreadPool, [this, Key, Path, Expected]()
    {
        TArray<uint8> Bytes;
        TArray<float> Heights;
        if (FFileHelper::LoadFileToArray(Bytes, *Path) &&
            Bytes.Num() == Expected * (int32)sizeof(float))
        {
            Heights.SetNumUninitialized(Expected);
            FMemory::Memcpy(Heights.GetData(), Bytes.GetData(), Bytes.Num());
        }
        else
        {
            // Missing tile (scan gap / not fetched yet): flat at datum and
            // logged, never invented terrain. Run fetch_dem_tiles.py.
            UE_LOG(LogTemp, Warning, TEXT("Atlas DEM tile missing: %s"), *Path);
            Heights.Init(0.f, Expected);
        }
        AsyncTask(ENamedThreads::GameThread, [this, Key, Heights = MoveTemp(Heights)]() mutable
        {
            if (FTile* T = Tiles.Find(Key))
            {
                T->HeightsM = MoveTemp(Heights);
                T->bLoaded = true;
                BuildTileMesh(*T);
            }
        });
    });
}

float ATopoTileStreamer::SampleTile(const FTile& Tile, float U, float V) const
{
    const float X = FMath::Clamp(U, 0.f, 1.f) * (TileSize - 1);
    const float Y = FMath::Clamp(V, 0.f, 1.f) * (TileSize - 1);
    const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
    const int32 X1 = FMath::Min(X0 + 1, TileSize - 1), Y1 = FMath::Min(Y0 + 1, TileSize - 1);
    const float FX = X - X0, FY = Y - Y0;
    auto H = [&](int32 Cx, int32 Cy){ return Tile.HeightsM[Cy * TileSize + Cx]; };
    return FMath::Lerp(FMath::Lerp(H(X0,Y0), H(X1,Y0), FX),
                       FMath::Lerp(H(X0,Y1), H(X1,Y1), FX), FY);
}

void ATopoTileStreamer::BuildTileMesh(FTile& Tile)
{
    if (!Tile.Mesh)
    {
        Tile.Mesh = NewObject<UProceduralMeshComponent>(this);
        Tile.Mesh->RegisterComponent();
        Tile.Mesh->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
        Tile.Mesh->bUseAsyncCooking = true;
        if (TerrainMaterial) Tile.Mesh->SetMaterial(0, TerrainMaterial);
    }
    const int32 N = (TileSize - 1) / MeshStep + 1;
    TArray<FVector> Verts; TArray<int32> Tris; TArray<FVector2D> UVs;
    TArray<FVector> Normals; TArray<FProcMeshTangent> Tangents;
    Verts.Reserve(N * N); UVs.Reserve(N * N);
    const float StepCm = TileWorldCm / (N - 1);
    const FVector2D Origin(Tile.Key.X * TileWorldCm, Tile.Key.Y * TileWorldCm);
    for (int32 Y = 0; Y < N; ++Y)
        for (int32 X = 0; X < N; ++X)
        {
            const float U = (float)X / (N - 1), V = (float)Y / (N - 1);
            const float Z = SampleTile(Tile, U, V) * 100.f * World.VerticalExaggeration;
            Verts.Add(FVector(Origin.X + X * StepCm, Origin.Y + Y * StepCm, Z));
            UVs.Add(FVector2D(U, V));
        }
    for (int32 Y = 0; Y < N - 1; ++Y)
        for (int32 X = 0; X < N - 1; ++X)
        {
            const int32 A = Y * N + X, B = A + 1, C = A + N, D = C + 1;
            Tris.Append({A, C, B, B, C, D});
        }
    Tile.Mesh->CreateMeshSection(0, Verts, Tris, Normals, UVs,
                                 TArray<FColor>(), Tangents, true);
}

bool ATopoTileStreamer::GetGroundHeightCm(FVector2D XY, float& OutZ) const
{
    const FIntPoint Key = WorldXYToTile(XY);
    const FTile* Tile = Tiles.Find(Key);
    if (!Tile || !Tile->bLoaded) return false;
    const float U = (XY.X - Key.X * TileWorldCm) / TileWorldCm;
    const float V = (XY.Y - Key.Y * TileWorldCm) / TileWorldCm;
    OutZ = SampleTile(*Tile, U, V) * 100.f * World.VerticalExaggeration;
    return true;
}
