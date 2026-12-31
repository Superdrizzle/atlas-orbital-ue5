#pragma once
#include "CoreMinimal.h"
#include "Components/Button.h"
#include "AtlasCardButton.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtlasCardClicked, FString, ActionId);

/** Button that carries its selection id ("world:mars", "loc:jezero",
 *  "model:perseverance") so one handler serves every card.
 *  UButton has no NativeConstruct(), so UAtlasSelectWidget::MakeCard binds
 *  OnClicked to HandleClicked right after creating the button. */
UCLASS()
class ATLASORBITALUE5_API UAtlasCardButton : public UButton
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadWrite, Category="Atlas")
    FString ActionId;

    UPROPERTY(BlueprintAssignable, Category="Atlas")
    FOnAtlasCardClicked OnCardClicked;

    UFUNCTION()
    void HandleClicked() { OnCardClicked.Broadcast(ActionId); }
};
