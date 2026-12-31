#pragma once
#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "GameFramework/GameModeBase.h"
#include "AtlasSelectGameMode.generated.h"

class UAtlasSelectWidget;

/** SelectMap game mode: UI-only flow. Spawns no pawn and puts the cursor /
 *  keyboard focus on the selection widget (world -> location -> model).
 *  Set as GlobalDefaultGameMode in DefaultEngine.ini; TraverseMap overrides
 *  it with ATraverseGameMode in the map's World Settings. */
UCLASS()
class ATLASORBITALUE5_API AAtlasSelectGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAtlasSelectGameMode();
    virtual void BeginPlay() override;

    /** Optional Blueprint subclass of UAtlasSelectWidget to use instead of
     *  the built-in C++ layout. */
    UPROPERTY(EditDefaultsOnly, Category="Atlas")
    TSubclassOf<UAtlasSelectWidget> SelectWidgetClass;

private:
    UPROPERTY() UAtlasSelectWidget* SelectWidget = nullptr;
};
