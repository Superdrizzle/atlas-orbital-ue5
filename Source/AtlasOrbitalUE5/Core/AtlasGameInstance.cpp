#include "AtlasGameInstance.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY(LogAtlas);

namespace
{
    FLinearColor ParseHexColor(const FString& Hex)
    {
        if (Hex.IsEmpty()) return FLinearColor::White;
        return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
    }

    FString JsonString(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field)
    {
        FString Value;
        return (Obj.IsValid() && Obj->TryGetStringField(Field, Value)) ? Value : FString();
    }

    double JsonNumber(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, double Default)
    {
        double Value = Default;
        return (Obj.IsValid() && Obj->TryGetNumberField(Field, Value)) ? Value : Default;
    }

    bool JsonBool(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, bool Default)
    {
        bool Value = Default;
        return (Obj.IsValid() && Obj->TryGetBoolField(Field, Value)) ? Value : Default;
    }

    bool ReadJsonFile(const FString& RelativeToContent, TSharedPtr<FJsonObject>& OutRoot)
    {
        // Catalogues live in Content/Data/*.json. Data/worlds.json is staged
        // into the .pak by DefaultGame.ini, so this works in packaged builds too.
        FString Text;
        const FString Full = FPaths::ProjectContentDir() / RelativeToContent;
        if (!FFileHelper::LoadFileToString(Text, *Full))
        {
            UE_LOG(LogAtlas, Error, TEXT("Missing catalogue file: %s"), *Full);
            return false;
        }
        const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
        if (!FJsonSerializer::Deserialize(Reader, OutRoot) || !OutRoot.IsValid())
        {
            UE_LOG(LogAtlas, Error, TEXT("Failed to parse catalogue JSON: %s"), *Full);
            return false;
        }
        return true;
    }
}

void UAtlasGameInstance::Init()
{
    Super::Init();
    // Content/Data/worlds.json + models.json ship with the project and are
    // regenerated from the Atlas app data by Scripts/import_atlas.py.
    const bool bWorlds = LoadWorlds(TEXT("Data/worlds.json"));
    const bool bModels = LoadModels(TEXT("Data/models.json"));
    EnsureSelectionIsValid();
    UE_LOG(LogAtlas, Log, TEXT("Atlas catalogue: %d worlds, %d models (worlds.json %s, models.json %s)"),
        Worlds.Num(), Models.Num(),
        bWorlds ? TEXT("ok") : TEXT("FAILED"), bModels ? TEXT("ok") : TEXT("FAILED"));
}

bool UAtlasGameInstance::LoadWorlds(const FString& RelativeToContent)
{
    TSharedPtr<FJsonObject> Root;
    if (!ReadJsonFile(RelativeToContent, Root)) return false;

    const TArray<TSharedPtr<FJsonValue>>* WorldValues = nullptr;
    if (!Root->TryGetArrayField(TEXT("worlds"), WorldValues) || !WorldValues) return false;

    Worlds.Reset();
    for (const TSharedPtr<FJsonValue>& WorldValue : *WorldValues)
    {
        const TSharedPtr<FJsonObject> Obj = WorldValue.IsValid() ? WorldValue->AsObject() : nullptr;
        if (!Obj.IsValid()) continue;

        FAtlasWorld World;
        World.Id = JsonString(Obj, TEXT("id"));
        if (World.Id.IsEmpty()) continue;
        World.Name = JsonString(Obj, TEXT("name"));
        World.Accent = ParseHexColor(JsonString(Obj, TEXT("accent")));
        World.RadiusKm = JsonNumber(Obj, TEXT("radiusKm"), World.RadiusKm);
        World.Gravity = (float)JsonNumber(Obj, TEXT("gravityCmS2"), World.Gravity);
        World.DemSource = JsonString(Obj, TEXT("demSource"));
        World.DemTileRoot = JsonString(Obj, TEXT("demTileRoot"));
        World.MetersPerPixel = (float)JsonNumber(Obj, TEXT("metersPerPixel"), World.MetersPerPixel);
        World.VerticalExaggeration = (float)JsonNumber(Obj, TEXT("verticalExaggeration"), 1.0);
        if (World.Gravity <= 0.f) World.Gravity = 1.f;
        if (World.MetersPerPixel <= 0.f) World.MetersPerPixel = 1.f;
        if (World.VerticalExaggeration <= 0.f) World.VerticalExaggeration = 1.f;

        const TArray<TSharedPtr<FJsonValue>>* LocationValues = nullptr;
        if (Obj->TryGetArrayField(TEXT("locations"), LocationValues) && LocationValues)
        {
            for (const TSharedPtr<FJsonValue>& LocationValue : *LocationValues)
            {
                const TSharedPtr<FJsonObject> LocObj = LocationValue.IsValid() ? LocationValue->AsObject() : nullptr;
                if (!LocObj.IsValid()) continue;

                FAtlasLocation Location;
                Location.Id = JsonString(LocObj, TEXT("id"));
                if (Location.Id.IsEmpty()) continue;
                Location.Name = JsonString(LocObj, TEXT("name"));
                Location.Subtitle = JsonString(LocObj, TEXT("subtitle"));
                Location.Category = JsonString(LocObj, TEXT("category"));
                Location.Type = JsonString(LocObj, TEXT("type"));
                Location.Tag = JsonString(LocObj, TEXT("tag"));
                Location.Latitude = JsonNumber(LocObj, TEXT("lat"), 0.0);
                Location.Longitude = JsonNumber(LocObj, TEXT("lon"), 0.0);
                Location.Description = JsonString(LocObj, TEXT("description"));
                Location.Keywords = JsonString(LocObj, TEXT("keywords"));
                Location.HeroImageUrl = JsonString(LocObj, TEXT("heroImageUrl"));

                const TArray<TSharedPtr<FJsonValue>>* FactValues = nullptr;
                if (LocObj->TryGetArrayField(TEXT("facts"), FactValues) && FactValues)
                {
                    for (const TSharedPtr<FJsonValue>& FactValue : *FactValues)
                    {
                        const TSharedPtr<FJsonObject> FactObj = FactValue.IsValid() ? FactValue->AsObject() : nullptr;
                        if (!FactObj.IsValid()) continue;
                        FAtlasFact Fact;
                        Fact.Key = JsonString(FactObj, TEXT("key"));
                        Fact.Value = JsonString(FactObj, TEXT("value"));
                        if (!Fact.Key.IsEmpty()) Location.Facts.Add(MoveTemp(Fact));
                    }
                }
                World.Locations.Add(MoveTemp(Location));
            }
        }
        Worlds.Add(MoveTemp(World));
    }
    return Worlds.Num() > 0;
}

bool UAtlasGameInstance::LoadModels(const FString& RelativeToContent)
{
    TSharedPtr<FJsonObject> Root;
    if (!ReadJsonFile(RelativeToContent, Root)) return false;

    const TArray<TSharedPtr<FJsonValue>>* ModelValues = nullptr;
    if (!Root->TryGetArrayField(TEXT("models"), ModelValues) || !ModelValues) return false;

    Models.Reset();
    for (const TSharedPtr<FJsonValue>& ModelValue : *ModelValues)
    {
        const TSharedPtr<FJsonObject> Obj = ModelValue.IsValid() ? ModelValue->AsObject() : nullptr;
        if (!Obj.IsValid()) continue;

        FAtlasModel Model;
        Model.Id = JsonString(Obj, TEXT("id"));
        if (Model.Id.IsEmpty()) continue;
        Model.Name = JsonString(Obj, TEXT("name"));
        Model.World = JsonString(Obj, TEXT("world"));
        Model.GlbUrl = JsonString(Obj, TEXT("glbUrl"));
        Model.ImageUrl = JsonString(Obj, TEXT("imageUrl"));
        Model.MeshPath = FSoftObjectPath(JsonString(Obj, TEXT("meshPath")));
        Model.Scale = (float)JsonNumber(Obj, TEXT("scale"), 1.0);
        if (Model.Scale <= 0.f) Model.Scale = 1.f;
        Model.GroundOffsetCm = (float)JsonNumber(Obj, TEXT("groundOffsetCm"), 0.0);
        Model.bCanDrive = JsonBool(Obj, TEXT("canDrive"), true);
        Models.Add(MoveTemp(Model));
    }
    return Models.Num() > 0;
}

void UAtlasGameInstance::EnsureSelectionIsValid()
{
    if (!FindWorld(SelectedWorldId) && Worlds.Num() > 0)
    {
        SelectedWorldId = Worlds[0].Id;
    }
    if (!FindModel(SelectedModelId) && Models.Num() > 0)
    {
        SelectedModelId = FindModel(TEXT("perseverance")) ? TEXT("perseverance") : Models[0].Id;
    }
    const FAtlasWorld* World = FindWorld(SelectedWorldId);
    if (World && !FindLocation(SelectedWorldId, SelectedLocationId))
    {
        // Default to the location that shares the selected model's name
        // (Mars + perseverance -> Jezero's Perseverance pin), else the first pin.
        SelectedLocationId = World->Locations.ContainsByPredicate(
            [this](const FAtlasLocation& L) { return L.Id == SelectedModelId; })
            ? SelectedModelId
            : (World->Locations.Num() > 0 ? World->Locations[0].Id : FString());
    }
}

const FAtlasWorld* UAtlasGameInstance::FindWorld(const FString& Id) const
{
    return Worlds.FindByPredicate([&Id](const FAtlasWorld& W) { return W.Id == Id; });
}

const FAtlasLocation* UAtlasGameInstance::FindLocation(const FString& WorldId, const FString& LocationId) const
{
    const FAtlasWorld* World = FindWorld(WorldId);
    if (!World || LocationId.IsEmpty()) return nullptr;
    return World->Locations.FindByPredicate([&LocationId](const FAtlasLocation& L) { return L.Id == LocationId; });
}

const FAtlasModel* UAtlasGameInstance::FindModel(const FString& Id) const
{
    return Models.FindByPredicate([&Id](const FAtlasModel& M) { return M.Id == Id; });
}

bool UAtlasGameInstance::TryFindWorld(const FString& Id, FAtlasWorld& OutWorld) const
{
    if (const FAtlasWorld* Found = FindWorld(Id)) { OutWorld = *Found; return true; }
    return false;
}

bool UAtlasGameInstance::TryFindLocation(const FString& WorldId, const FString& LocationId, FAtlasLocation& OutLocation) const
{
    if (const FAtlasLocation* Found = FindLocation(WorldId, LocationId)) { OutLocation = *Found; return true; }
    return false;
}

bool UAtlasGameInstance::TryFindModel(const FString& Id, FAtlasModel& OutModel) const
{
    if (const FAtlasModel* Found = FindModel(Id)) { OutModel = *Found; return true; }
    return false;
}
