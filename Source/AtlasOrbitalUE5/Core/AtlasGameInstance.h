#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "AtlasTypes.h"
#include "AtlasGameInstance.generated.h"

/** Holds catalogue + the player's three selections across map loads:
 *  world -> location (normal Atlas flow) -> model -> Traverse. */
UCLASS()
class ATLASORBITALUE5_API UAtlasGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;

    UPROPERTY(BlueprintReadOnly) TArray<FAtlasWorld> Worlds;
    UPROPERTY(BlueprintReadOnly) TArray<FAtlasModel> Models;

    UPROPERTY(BlueprintReadWrite) FString SelectedWorldId = TEXT("mars");
    UPROPERTY(BlueprintReadWrite) FString SelectedLocationId;
    UPROPERTY(BlueprintReadWrite) FString SelectedModelId = TEXT("perseverance");

    UFUNCTION(BlueprintCallable) const FAtlasWorld* FindWorld(const FString& Id) const;
    UFUNCTION(BlueprintCallable) const FAtlasLocation* FindLocation(const FString& WorldId, const FString& LocationId) const;
    UFUNCTION(BlueprintCallable) const FAtlasModel* FindModel(const FString& Id) const;

private:
    bool LoadCatalogue(const FString& RelativePath);
};
