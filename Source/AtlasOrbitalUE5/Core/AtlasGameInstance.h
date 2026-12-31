#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "AtlasTypes.h"
#include "AtlasGameInstance.generated.h"

/** Holds the catalogue + the player's three selections across map loads:
 *  world -> location (normal Atlas flow) -> model -> Traverse. */
UCLASS()
class ATLASORBITALUE5_API UAtlasGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;

    UPROPERTY(BlueprintReadOnly, Category="Atlas") TArray<FAtlasWorld> Worlds;
    UPROPERTY(BlueprintReadOnly, Category="Atlas") TArray<FAtlasModel> Models;

    UPROPERTY(BlueprintReadWrite, Category="Atlas") FString SelectedWorldId = TEXT("mars");
    UPROPERTY(BlueprintReadWrite, Category="Atlas") FString SelectedLocationId;
    UPROPERTY(BlueprintReadWrite, Category="Atlas") FString SelectedModelId = TEXT("perseverance");

    // C++ accessors. (Pointers to USTRUCTs cannot be returned from UFUNCTIONs,
    // so these are plain C++ and the TryFind* wrappers are the Blueprint API.)
    const FAtlasWorld* FindWorld(const FString& Id) const;
    const FAtlasLocation* FindLocation(const FString& WorldId, const FString& LocationId) const;
    const FAtlasModel* FindModel(const FString& Id) const;

    UFUNCTION(BlueprintCallable, Category="Atlas") bool TryFindWorld(const FString& Id, FAtlasWorld& OutWorld) const;
    UFUNCTION(BlueprintCallable, Category="Atlas") bool TryFindLocation(const FString& WorldId, const FString& LocationId, FAtlasLocation& OutLocation) const;
    UFUNCTION(BlueprintCallable, Category="Atlas") bool TryFindModel(const FString& Id, FAtlasModel& OutModel) const;

    /** Repairs the current selection so it always points at an existing
     *  world / location / model where possible. Called after loading the
     *  catalogue and by the game modes before reading the selection. */
    UFUNCTION(BlueprintCallable, Category="Atlas") void EnsureSelectionIsValid();

private:
    bool LoadWorlds(const FString& RelativeToContent);
    bool LoadModels(const FString& RelativeToContent);
};
