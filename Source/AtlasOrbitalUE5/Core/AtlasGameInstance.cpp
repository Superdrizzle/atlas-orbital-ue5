#include "AtlasGameInstance.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

static FLinearColor ParseHex(const FString& Hex)
{
    FColor C = FColor::FromHex(Hex);
    return FLinearColor(C);
}

void UAtlasGameInstance::Init()
{
    Super::Init();
    // Content/Data/worlds.json + models.json ship with the project and are
    // regenerated from the Android Atlas Orbital data by Scripts/import_atlas.py.
    if (!LoadCatalogue(TEXT("Content/Data/worlds.json")))
        UE_LOG(LogTemp, Error, TEXT("Atlas: worlds.json missing - run Scripts/import_atlas.py"));
    LoadCatalogue(TEXT("Content/Data/models.json"));
}

bool UAtlasGameInstance::LoadCatalogue(const FString& RelativePath)
{
    FString Text;
    const FString Full = FPaths::ProjectDir() / RelativePath;
    if (!FFileHelper::LoadFileToString(Text, *Full)) return false;
    TSharedPtr<FJsonObject> Root;
    auto Reader = TJsonReaderFactory<>::Create(Text);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) return false;

    for (auto& V : Root->GetArrayField(TEXT("worlds")))
    {
        auto O = V->AsObject(); FAtlasWorld W;
        W.Id = O->GetStringField(TEXT("id"));
        W.Name = O->GetStringField(TEXT("name"));
        W.Accent = ParseHex(O->GetStringField(TEXT("accent")));
        W.RadiusKm = O->GetNumberField(TEXT("radiusKm"));
        W.Gravity = (float)O->GetNumberField(TEXT("gravityCmS2"));
        W.DemSource = O->GetStringField(TEXT("demSource"));
        W.DemTileRoot = O->GetStringField(TEXT("demTileRoot"));
        W.MetersPerPixel = (float)O->GetNumberField(TEXT("metersPerPixel"));
        for (auto& LV : O->GetArrayField(TEXT("locations")))
        {
            auto LO = LV->AsObject(); FAtlasLocation L;
            L.Id = LO->GetStringField(TEXT("id"));
            L.Name = LO->GetStringField(TEXT("name"));
            L.Latitude = LO->GetNumberField(TEXT("lat"));
            L.Longitude = LO->GetNumberField(TEXT("lon"));
            L.Description = LO->GetStringField(TEXT("description"));
            L.HeroImageUrl = LO->GetStringField(TEXT("heroImageUrl"));
            W.Locations.Add(L);
        }
        Worlds.Add(W);
    }
    for (auto& V : Root->GetArrayField(TEXT("models")))
    {
        auto O = V->AsObject(); FAtlasModel M;
        M.Id = O->GetStringField(TEXT("id"));
        M.Name = O->GetStringField(TEXT("name"));
        M.World = O->GetStringField(TEXT("world"));
        M.GlbUrl = O->GetStringField(TEXT("glbUrl"));
        M.ImageUrl = O->GetStringField(TEXT("imageUrl"));
        M.MeshPath = FSoftObjectPath(O->GetStringField(TEXT("meshPath")));
        M.Scale = (float)O->GetNumberField(TEXT("scale"));
        M.GroundOffsetCm = (float)O->GetNumberField(TEXT("groundOffsetCm"));
        M.bCanDrive = O->GetBoolField(TEXT("canDrive"));
        Models.Add(M);
    }
    return true;
}

const FAtlasWorld* UAtlasGameInstance::FindWorld(const FString& Id) const
{ return Worlds.FindByPredicate([&](const FAtlasWorld& W){ return W.Id == Id; }); }

const FAtlasLocation* UAtlasGameInstance::FindLocation(const FString& WorldId, const FString& LocationId) const
{
    const FAtlasWorld* W = FindWorld(WorldId);
    return W ? W->Locations.FindByPredicate([&](const FAtlasLocation& L){ return L.Id == LocationId; }) : nullptr;
}

const FAtlasModel* UAtlasGameInstance::FindModel(const FString& Id) const
{ return Models.FindByPredicate([&](const FAtlasModel& M){ return M.Id == Id; }); }
