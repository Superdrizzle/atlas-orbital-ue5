#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/AtlasTypes.h"
#include "TopoTileStreamer.generated.h"

class UProceduralMeshComponent;

/**
 * Streams real topographic heightmap tiles around the player and builds a
 * ground mesh from them as the player moves.
 *
 * Tile format (written by Scripts/fetch_dem_tiles.py):
 *   Content/Data/DEM/<world>/<tileX>_<tileY>.f32
 *   raw little-endian float32 elevations in metres, TileSize x TileSize,
 *   row-major north->south, plus a .json sidecar. Tiles are equirectangular
 *   cuts of the world's global DEM mosaic (Mars MOLA, Moon LOLA, Mercury
 *   MESSENGER MLA/DEM, Venus Magellan, Titan Cassini SAR topo, Ceres/Vesta
 *   Dawn, Enceladus/Rhea Cassini).
 *
 * Tile (0,0) is CENTRED on the selected location (the script puts the
 * location pixel at the tile's centre sample). Tile Key spans
 * [(Key - 0.5) * TileWorldCm, (Key + 0.5) * TileWorldCm] and neighbouring
 * tiles share their edge sample row/column, so the mesh is seamless.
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

    /** Call before the first Tick: which world + where the player starts. */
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
        FIntPoint Key = FIntPoint::ZeroValue;
        TArray<float> HeightsM;        // TileSize*TileSize, metres
        UProceduralMeshComponent* Mesh = nullptr;
        bool bLoaded = false;
        int32 LoadSerial = 0;          // rejects callbacks from discarded loads
    };

    FAtlasWorld World;
    double OriginLat = 0.0;
    double OriginLon = 0.0;
    double TileWorldCm = 0.0;          // tile edge length in Unreal cm
    TMap<FIntPoint, FTile> Tiles;
    FIntPoint CentreTile = FIntPoint(INT32_MAX, INT32_MAX);
    int32 NextLoadSerial = 1;

    FIntPoint WorldXYToTile(FVector2D XY) const;
    FVector2D TileMinCorner(FIntPoint Key) const;
    FString TilePath(FIntPoint Key) const;
    void ClearTiles();
    void EnsureTilesAround(FIntPoint Centre);
    void LoadTileAsync(FIntPoint Key);
    void BuildTileMesh(FTile& Tile);
    float SampleTile(const FTile& Tile, float U, float V) const; // bilinear, metres
};
