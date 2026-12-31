#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TraverseGameMode.generated.h"

/** TraverseMap game mode: reads the three selections, spawns the DEM tile
 *  streamer centred on the location and the model pawn on the surface. */
UCLASS()
class ATLASORBITALUE5_API ATraverseGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ATraverseGameMode();
    virtual void BeginPlay() override;
};
