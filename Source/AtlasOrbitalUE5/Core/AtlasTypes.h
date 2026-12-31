#pragma once
#include "CoreMinimal.h"
#include "AtlasTypes.generated.h"

/** One selectable place on a world. Lat/Lon are planetographic degrees,
 *  longitude east-positive in [-180,180] (converted on import). */
USTRUCT(BlueprintType)
struct FAtlasLocation
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FString Id;
    UPROPERTY(BlueprintReadOnly) FString Name;
    UPROPERTY(BlueprintReadOnly) double Latitude = 0.0;
    UPROPERTY(BlueprintReadOnly) double Longitude = 0.0;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) FString HeroImageUrl;
};

/** A world with a complete (or best-available, honestly labelled) orbital scan. */
USTRUCT(BlueprintType)
struct FAtlasWorld
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FString Id;            // mars, moon, venus...
    UPROPERTY(BlueprintReadOnly) FString Name;
    UPROPERTY(BlueprintReadOnly) FLinearColor Accent;    // interface colour code
    UPROPERTY(BlueprintReadOnly) double RadiusKm = 3389.5;
    UPROPERTY(BlueprintReadOnly) float Gravity = 371.f;  // cm/s^2
    UPROPERTY(BlueprintReadOnly) FString DemSource;      // human-readable credit
    UPROPERTY(BlueprintReadOnly) FString DemTileRoot;    // Data/DEM/<id>/{z}/{x}_{y}.f32
    UPROPERTY(BlueprintReadOnly) float MetersPerPixel = 463.f;
    UPROPERTY(BlueprintReadOnly) float VerticalExaggeration = 1.f;
    UPROPERTY(BlueprintReadOnly) TArray<FAtlasLocation> Locations;
};

/** A selectable 3D model (rover / lander / spacecraft). */
USTRUCT(BlueprintType)
struct FAtlasModel
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FString Id;
    UPROPERTY(BlueprintReadOnly) FString Name;
    UPROPERTY(BlueprintReadOnly) FString World;          // home world id, or "any"
    UPROPERTY(BlueprintReadOnly) FString GlbUrl;         // NASA source GLB
    UPROPERTY(BlueprintReadOnly) FString ImageUrl;       // real photo for the card
    /** Imported in-editor from GlbUrl (glTF importer): /Game/Models/<Id> */
    UPROPERTY(BlueprintReadOnly) FSoftObjectPath MeshPath;
    UPROPERTY(BlueprintReadOnly) float Scale = 1.f;
    UPROPERTY(BlueprintReadOnly) float GroundOffsetCm = 0.f;
    UPROPERTY(BlueprintReadOnly) bool bCanDrive = true;   // false = hover/orbit craft
};
