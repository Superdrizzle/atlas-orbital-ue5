#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/AtlasTypes.h"
#include "TopoTileStreamer.generated.h"

class UProceduralMeshComponent;

/**
 * Streams real topographic heightmap tiles around the player and builds a
 * ground plane from them as the player moves.
 *
 * Tile format (written by Scripts/fetch_dem_tiles.py):
 *   Data/DEM/<world>/<zoom>/<tileX>_<tileY>.f32
 *   raw little-endian float32 elevations in metres, TileSize x TileSize,
 *   row-major north->south, plus a .json sidecar (origin lat/lon, m/px).
 * Tiles are equirectangular cuts of the world's global DEM mosaic
 * (Mars MOLA, Moon LOLA, Mercury MESSENGER MLA/DEM, Venus Magellan,
 *  Titan Cassini SAR topo, Ceres/Vesta Dawn, Enceladus/Rhea Cassini).
 *
 * The world is flattened locally: Unreal X = east, Y = south, Z = elevation,
 * origin at the selected location. 1 Unreal unit = 1 cm; terrain is built at
 * true scale by default (VerticalExaggeration configurable per world).
 */
UCLASS()
class ATLASORBITALUE5_API ATopoTileStreamer : public AActor
{
    GENERATED_BODY()
public:
    ATopoTileStreamer();
    virtual void Tick(float DeltaSeconds) override;

    /** Call before BeginPlay work: which world + where the player starts. */
    UFUNCTION(BlueprintCallable)
    void Configure(const FAtlasWorld& InWorld, double OriginLat, double OriginLon);

    /** Bilinear elevation (cm, Unreal Z) at a world XY, from loaded tiles.
     *  Returns false if that tile has not streamed in yet. */
    UFUNCTION(BlueprintCallable)
    bool GetGroundHeightCm(FVector2D WorldXY, float& OutZ) const;

    UPROPERTY(EditAnywhere, Category="Atlas|Terrain") int32 TileSize = 257;      // samples per tile edge
    UPROPERTY(EditAnywhere, Category="Atlas|Terrain") int32 ViewRadiusTiles = 2; // 5x5 tiles loaded
    UPROPERTY(EditAnywhere, Category="Atlas|Terrain") int32 MeshStep = 2;        // LOD: use every Nth sample
    UPROPERTY(EditAnywhere, Category="Atlas|Terrain") UMaterialInterface* TerrainMaterial = nullptr;

private:
    struct FTile
    {
        FIntPoint Key;                 // tile coords in DEM tile space
        TArray<float> HeightsM;        // TileSize*TileSize, metres
        UProceduralMeshComponent* Mesh = nullptr;
        bool bLoaded = false;
    };

    FAtlasWorld World;
    double OriginLat = 0, OriginLon = 0;
    float TileWorldCm = 0.f;           // tile edge length in Unreal cm
    TMap<FIntPoint, FTile> Tiles;
    FIntPoint CentreTile = FIntPoint(INT32_MAX, INT32_MAX);

    FIntPoint WorldXYToTile(FVector2D XY) const;
    FString TilePath(FIntPoint Key) const;
    void EnsureTilesAround(FIntPoint Centre);
    void LoadTileAsync(FIntPoint Key);
    void BuildTileMesh(FTile& Tile);
    float SampleTile(const FTile& Tile, float U, float V) const; // bilinear, metres
};
