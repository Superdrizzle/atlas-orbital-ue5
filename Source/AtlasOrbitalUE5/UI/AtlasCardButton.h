#pragma once
#include "CoreMinimal.h"
#include "Components/Button.h"
#include "AtlasCardButton.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtlasCardClicked, FString, ActionId);

/** Button that carries its selection id ("world:mars", "loc:jezero",
 *  "model:perseverance") so one handler serves every card. */
UCLASS()
class ATLASORBITALUE5_API UAtlasCardButton : public UButton
{
    GENERATED_BODY()
public:
    FString ActionId;
    FOnAtlasCardClicked OnCardClicked;
protected:
    virtual void NativeConstruct() override;
private:
    UFUNCTION() void HandleClicked() { OnCardClicked.Broadcast(ActionId); }
};
