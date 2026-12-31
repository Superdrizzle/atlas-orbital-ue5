#include "TopoTileStreamer.h"
#include "ProceduralMeshComponent.h"
#include "Async/Async.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ATopoTileStreamer::ATopoTileStreamer()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ATopoTileStreamer::Configure(const FAtlasWorld& InWorld, double InLat, double InLon)
{
    World = InWorld;
    OriginLat = InLat;
    OriginLon = InLon;
    TileSize = FMath::Max(TileSize, 2);
    MeshStep = FMath::Max(MeshStep, 1);
    // Tile edge: (TileSize-1) samples * DEM resolution, metres -> cm.
    TileWorldCm = (double)(TileSize - 1) * (double)World.MetersPerPixel * 100.0;
    ClearTiles();
    CentreTile = FIntPoint(INT32_MAX, INT32_MAX); // force first stream
}

void ATopoTileStreamer::ClearTiles()
{
    for (auto& Pair : Tiles)
    {
        if (Pair.Value.Mesh)
        {
            Pair.Value.Mesh->DestroyComponent();
            Pair.Value.Mesh = nullptr;
        }
    }
    Tiles.Reset();
}

FIntPoint ATopoTileStreamer::WorldXYToTile(FVector2D XY) const
{
    if (TileWorldCm <= 0.0) return FIntPoint::ZeroValue;
    // Tile (0,0) is centred on the origin, so tile K covers
    // [(K - 0.5) * TileWorldCm, (K + 0.5) * TileWorldCm).
    return FIntPoint(
        FMath::FloorToInt((float)(XY.X / TileWorldCm + 0.5)),
        FMath::FloorToInt((float)(XY.Y / TileWorldCm + 0.5)));
}

FVector2D ATopoTileStreamer::TileMinCorner(FIntPoint Key) const
{
    return FVector2D(((double)Key.X - 0.5) * TileWorldCm,
                     ((double)Key.Y - 0.5) * TileWorldCm);
}

FString ATopoTileStreamer::TilePath(FIntPoint Key) const
{
    // DemTileRoot is relative to Content/ (e.g. "Data/DEM/mars"). Using
    // ProjectContentDir keeps it working in packaged/staged builds too.
    FString Root = World.DemTileRoot;
    if (Root.IsEmpty())
    {
        Root = TEXT("Data/DEM/") + World.Id;
    }
    return FPaths::ProjectContentDir() / Root /
        FString::Printf(TEXT("%d_%d.f32"), Key.X, Key.Y);
}

void ATopoTileStreamer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!Pawn || TileWorldCm <= 0.0) return;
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
    {
        for (int32 X = -ViewRadiusTiles; X <= ViewRadiusTiles; ++X)
        {
            const FIntPoint Key = Centre + FIntPoint(X, Y);
            Wanted.Add(Key);
            if (!Tiles.Contains(Key)) LoadTileAsync(Key);
        }
    }
    for (auto It = Tiles.CreateIterator(); It; ++It)
    {
        if (!Wanted.Contains(It.Key()))
        {
            if (It.Value().Mesh) It.Value().Mesh->DestroyComponent();
            It.RemoveCurrent();
        }
    }
}

void ATopoTileStreamer::LoadTileAsync(FIntPoint Key)
{
    if (Tiles.Contains(Key)) return;
    FTile& Tile = Tiles.Add(Key);
    Tile.Key = Key;
    Tile.LoadSerial = NextLoadSerial++;
    const int32 Serial = Tile.LoadSerial;
    const FString Path = TilePath(Key);
    const int32 Expected = TileSize * TileSize;
    const TWeakObjectPtr<ATopoTileStreamer> WeakThis(this);

    // Disk IO off the game thread; mesh build back on it. Neither lambda
    // captures a raw 'this' - the weak pointer is checked on the game thread
    // so late callbacks after the actor/tile is gone are harmless.
    Async(EAsyncExecution::ThreadPool, [WeakThis, Key, Serial, Path, Expected]()
    {
        TArray<float> Heights;
        TArray<uint8> Bytes;
        bool bFound = false;
        if (FFileHelper::LoadFileToArray(Bytes, *Path) &&
            Bytes.Num() == Expected * (int32)sizeof(float))
        {
            Heights.SetNumUninitialized(Expected);
            FMemory::Memcpy(Heights.GetData(), Bytes.GetData(), (SIZE_T)Bytes.Num());
            bFound = true;
        }
        else
        {
            // Missing tile (scan gap / not fetched yet): flat at datum.
            // Never invent terrain - run Scripts/fetch_dem_tiles.py.
            Heights.Init(0.f, Expected);
        }
        const int32 BytesRead = Bytes.Num();

        AsyncTask(ENamedThreads::GameThread,
            [WeakThis, Key, Serial, Path, Heights = MoveTemp(Heights), bFound, BytesRead, Expected]() mutable
        {
            ATopoTileStreamer* Self = WeakThis.Get();
            if (!Self || Self->IsActorBeingDestroyed()) return;
            FTile* T = Self->Tiles.Find(Key);
            if (!T || T->LoadSerial != Serial || T->bLoaded) return;
            if (!bFound)
            {
                UE_LOG(LogAtlas, Warning,
                    TEXT("Atlas DEM tile missing or malformed: %s (%d bytes, expected %d) - flat fallback. Run Scripts/fetch_dem_tiles.py."),
                    *Path, BytesRead, Expected * (int32)sizeof(float));
            }
            T->HeightsM = MoveTemp(Heights);
            T->bLoaded = true;
            Self->BuildTileMesh(*T);
        });
    });
}

float ATopoTileStreamer::SampleTile(const FTile& Tile, float U, float V) const
{
    if (Tile.HeightsM.Num() != TileSize * TileSize) return 0.f;
    const float X = FMath::Clamp(U, 0.f, 1.f) * (TileSize - 1);
    const float Y = FMath::Clamp(V, 0.f, 1.f) * (TileSize - 1);
    const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
    const int32 X1 = FMath::Min(X0 + 1, TileSize - 1), Y1 = FMath::Min(Y0 + 1, TileSize - 1);
    const float FX = X - (float)X0, FY = Y - (float)Y0;
    auto H = [&](int32 Cx, int32 Cy) { return Tile.HeightsM[Cy * TileSize + Cx]; };
    return FMath::Lerp(FMath::Lerp(H(X0, Y0), H(X1, Y0), FX),
                       FMath::Lerp(H(X0, Y1), H(X1, Y1), FX), FY);
}

void ATopoTileStreamer::BuildTileMesh(FTile& Tile)
{
    if (!Tile.Mesh)
    {
        Tile.Mesh = NewObject<UProceduralMeshComponent>(this);
        Tile.Mesh->RegisterComponent();
        Tile.Mesh->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
        Tile.Mesh->bUseAsyncCooking = false; // no collision cooked; mesh only
        if (TerrainMaterial) Tile.Mesh->SetMaterial(0, TerrainMaterial);
    }

    const int32 N = (TileSize - 1) / MeshStep + 1;
    if (N < 2) return;
    TArray<FVector> Verts;
    TArray<int32> Tris;
    TArray<FVector2D> UVs;
    TArray<FVector> Normals;
    TArray<FProcMeshTangent> Tangents;
    Verts.Reserve(N * N);
    UVs.Reserve(N * N);
    Normals.Reserve(N * N);
    Tangents.Reserve(N * N);
    Tris.Reserve((N - 1) * (N - 1) * 6);

    const double StepCm = TileWorldCm / (double)(N - 1);
    const FVector2D Min = TileMinCorner(Tile.Key);
    const double ScaleZ = 100.0 * (double)World.VerticalExaggeration;
    for (int32 Y = 0; Y < N; ++Y)
    {
        for (int32 X = 0; X < N; ++X)
        {
            const float U = (float)X / (float)(N - 1);
            const float V = (float)Y / (float)(N - 1);
            const double Z = (double)SampleTile(Tile, U, V) * ScaleZ;
            Verts.Add(FVector(Min.X + (double)X * StepCm, Min.Y + (double)Y * StepCm, Z));
            UVs.Add(FVector2D(U, V));
        }
    }

    // Normals + tangents from the height grid (central differences).
    for (int32 Y = 0; Y < N; ++Y)
    {
        for (int32 X = 0; X < N; ++X)
        {
            const int32 Xm = FMath::Max(X - 1, 0), Xp = FMath::Min(X + 1, N - 1);
            const int32 Ym = FMath::Max(Y - 1, 0), Yp = FMath::Min(Y + 1, N - 1);
            const double Dx = (double)(Xp - Xm) * StepCm;
            const double Dy = (double)(Yp - Ym) * StepCm;
            const double Dzdx = Dx > 0.0
                ? (Verts[Y * N + Xp].Z - Verts[Y * N + Xm].Z) / Dx : 0.0;
            const double Dzdy = Dy > 0.0
                ? (Verts[Yp * N + X].Z - Verts[Ym * N + X].Z) / Dy : 0.0;
            Normals.Add(FVector(-Dzdx, -Dzdy, 1.0).GetSafeNormal());
            Tangents.Add(FProcMeshTangent(FVector(1.0, 0.0, Dzdx).GetSafeNormal(), false));
        }
    }

    // Unreal's front face is clockwise viewed from the front; viewed from
    // above (+Z) that is A -> B -> C / B -> D -> C, normal pointing up.
    for (int32 Y = 0; Y < N - 1; ++Y)
    {
        for (int32 X = 0; X < N - 1; ++X)
        {
            const int32 A = Y * N + X;
            const int32 B = A + 1;
            const int32 C = A + N;
            const int32 D = C + 1;
            Tris.Append({A, B, C, B, D, C});
        }
    }

    // UE5 takes FLinearColor vertex colours here; no collision needed.
    Tile.Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs,
        TArray<FLinearColor>(), Tangents, false, false);
}

bool ATopoTileStreamer::GetGroundHeightCm(FVector2D XY, float& OutZ) const
{
    if (TileWorldCm <= 0.0) return false;
    const FIntPoint Key = WorldXYToTile(XY);
    const FTile* Tile = Tiles.Find(Key);
    if (!Tile || !Tile->bLoaded || Tile->HeightsM.Num() != TileSize * TileSize) return false;
    const FVector2D Min = TileMinCorner(Key);
    const float U = (float)((XY.X - Min.X) / TileWorldCm);
    const float V = (float)((XY.Y - Min.Y) / TileWorldCm);
    OutZ = SampleTile(*Tile, U, V) * 100.f * World.VerticalExaggeration;
    return true;
}
