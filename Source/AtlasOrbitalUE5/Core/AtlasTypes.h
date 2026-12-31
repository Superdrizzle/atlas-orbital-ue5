#pragma once
#include "CoreMinimal.h"
#include "Math/Color.h"
#include "UObject/SoftObjectPath.h"
#include "AtlasTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogAtlas, Log, All);

/** One key/value fact shown on a location card (from the Atlas apps). */
USTRUCT(BlueprintType)
struct FAtlasFact
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Key;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Value;
};

/** One selectable place on a world. Lat/Lon are planetographic degrees,
 *  longitude east-positive in [-180,180] (folded on import). */
USTRUCT(BlueprintType)
struct FAtlasLocation
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Id;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Name;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Subtitle;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Category;   // mission / landmark
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Type;       // rover / lander / crater ...
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Tag;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") double Latitude = 0.0;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") double Longitude = 0.0;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Description;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") TArray<FAtlasFact> Facts;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Keywords;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString HeroImageUrl;
};

/** A world with a complete (or best-available, honestly labelled) orbital scan. */
USTRUCT(BlueprintType)
struct FAtlasWorld
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Id;            // mars, moon, venus...
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Name;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FLinearColor Accent = FLinearColor::White;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") double RadiusKm = 3389.5;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") float Gravity = 371.f;  // cm/s^2
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString DemSource;      // human-readable credit
    /** Relative to Content/: Data/DEM/<id> -> Content/Data/DEM/<id>/{x}_{y}.f32 */
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString DemTileRoot;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") float MetersPerPixel = 463.f;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") float VerticalExaggeration = 1.f;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") TArray<FAtlasLocation> Locations;
};

/** A selectable 3D model (rover / lander / spacecraft). */
USTRUCT(BlueprintType)
struct FAtlasModel
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Id;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString Name;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString World;          // home world id, or "any"
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString GlbUrl;         // NASA source GLB
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FString ImageUrl;       // real photo for the card
    /** Imported in-editor from GlbUrl (glTF importer): /Game/Models/<Id> */
    UPROPERTY(BlueprintReadOnly, Category="Atlas") FSoftObjectPath MeshPath;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") float Scale = 1.f;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") float GroundOffsetCm = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") bool bCanDrive = true;   // false = hover/orbit craft
};
