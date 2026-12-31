#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AtlasSelectWidget.generated.h"

class UVerticalBox;
class UButton;
class UTextBlock;
class UAtlasCardButton;

/**
 * Normal Atlas flow, in UMG:
 *   1. World grid (colour-coded cards, like the Android splash)
 *   2. Location list for that world (+ description / facts panel)
 *   3. Model selector (Rovers page: real photo cards)
 *   4. [ Traverse ] button -> loads TraverseMap with the three selections
 *
 * Works with NO Blueprint assets: NativeOnInitialized() builds a simple
 * three-column layout in C++ when the widget tree has no root. Restyle by
 * subclassing in Blueprint (WBP_AtlasSelect) and binding the same named
 * widgets (WorldBox, LocationBox, ModelBox, TraverseButton,
 * SelectionSummary, LocationDescription) - the C++ layout is then skipped.
 */
UCLASS()
class ATLASORBITALUE5_API UAtlasSelectWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;

protected:
    UPROPERTY(meta=(BindWidgetOptional)) UVerticalBox* WorldBox = nullptr;
    UPROPERTY(meta=(BindWidgetOptional)) UVerticalBox* LocationBox = nullptr;
    UPROPERTY(meta=(BindWidgetOptional)) UVerticalBox* ModelBox = nullptr;
    UPROPERTY(meta=(BindWidgetOptional)) UButton* TraverseButton = nullptr;
    UPROPERTY(meta=(BindWidgetOptional)) UTextBlock* SelectionSummary = nullptr;
    UPROPERTY(meta=(BindWidgetOptional)) UTextBlock* LocationDescription = nullptr;

private:
    void BuildDefaultLayout();
    void RebuildWorlds();
    void RebuildLocations();
    void RebuildModels();
    void RefreshSummary();
    UFUNCTION() void OnTraverseClicked();
    UFUNCTION() void OnCardClicked(FString ActionId);
    UAtlasCardButton* MakeCard(const FString& Label, FLinearColor Accent, const FString& ActionId, bool bSelected);
};
