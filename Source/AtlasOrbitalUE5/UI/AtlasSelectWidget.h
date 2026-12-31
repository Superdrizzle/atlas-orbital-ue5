#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AtlasSelectWidget.generated.h"

class UVerticalBox;
class UButton;
class UTextBlock;

/**
 * Normal Atlas flow, in UMG:
 *   1. World grid (colour-coded cards, like the Android splash)
 *   2. Location list for that world (+ description / hero image)
 *   3. Model selector (Rovers page: real photo cards)
 *   4. [ Traverse ] button -> loads TraverseMap with the three selections
 * Built in C++ so it works with no Blueprint assets; restyle by subclassing
 * in Blueprint (WBP_AtlasSelect) and binding the same named widgets.
 */
UCLASS()
class ATLASORBITALUE5_API UAtlasSelectWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual void NativeConstruct() override;

protected:
    UPROPERTY(meta=(BindWidgetOptional)) UVerticalBox* WorldBox;
    UPROPERTY(meta=(BindWidgetOptional)) UVerticalBox* LocationBox;
    UPROPERTY(meta=(BindWidgetOptional)) UVerticalBox* ModelBox;
    UPROPERTY(meta=(BindWidgetOptional)) UButton* TraverseButton;
    UPROPERTY(meta=(BindWidgetOptional)) UTextBlock* SelectionSummary;

private:
    void RebuildWorlds();
    void RebuildLocations();
    void RebuildModels();
    void RefreshSummary();
    UFUNCTION() void OnTraverseClicked();
    UFUNCTION() void OnCardClicked(FString ActionId);
    class UAtlasCardButton* MakeCard(const FString& Label, FLinearColor Accent, const FString& ActionId);
};
