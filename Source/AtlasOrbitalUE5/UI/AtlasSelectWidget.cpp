#include "AtlasSelectWidget.h"
#include "Core/AtlasGameInstance.h"
#include "Components/VerticalBox.h"
#include "Components/Button.h"
#include "AtlasCardButton.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

void UAtlasSelectWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (TraverseButton) TraverseButton->OnClicked.AddDynamic(this, &UAtlasSelectWidget::OnTraverseClicked);
    RebuildWorlds(); RebuildLocations(); RebuildModels(); RefreshSummary();
}

UAtlasCardButton* UAtlasSelectWidget::MakeCard(const FString& Label, FLinearColor Accent, const FString& ActionId)
{
    UAtlasCardButton* B = NewObject<UAtlasCardButton>(this);
    B->ActionId = ActionId;
    B->SetBackgroundColor(Accent);
    UTextBlock* T = NewObject<UTextBlock>(this);
    T->SetText(FText::FromString(Label));
    B->AddChild(T);
    B->OnCardClicked.AddDynamic(this, &UAtlasSelectWidget::OnCardClicked);
    return B;
}

void UAtlasSelectWidget::RebuildWorlds()
{
    if (!WorldBox) return;
    WorldBox->ClearChildren();
    auto* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    for (const FAtlasWorld& W : GI->Worlds)
        WorldBox->AddChild(MakeCard(W.Name, W.Accent, TEXT("world:") + W.Id));
}

void UAtlasSelectWidget::RebuildLocations()
{
    if (!LocationBox) return;
    LocationBox->ClearChildren();
    auto* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    const FAtlasWorld* W = GI->FindWorld(GI->SelectedWorldId);
    if (!W) return;
    for (const FAtlasLocation& L : W->Locations)
        LocationBox->AddChild(MakeCard(L.Name, W->Accent, TEXT("loc:") + L.Id));
}

void UAtlasSelectWidget::RebuildModels()
{
    if (!ModelBox) return;
    ModelBox->ClearChildren();
    auto* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    for (const FAtlasModel& M : GI->Models)
        ModelBox->AddChild(MakeCard(M.Name, FLinearColor(0.05f,0.1f,0.25f), TEXT("model:") + M.Id));
}

void UAtlasSelectWidget::RefreshSummary()
{
    if (!SelectionSummary) return;
    auto* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    const FAtlasWorld* W = GI->FindWorld(GI->SelectedWorldId);
    const FAtlasLocation* L = GI->FindLocation(GI->SelectedWorldId, GI->SelectedLocationId);
    const FAtlasModel* M = GI->FindModel(GI->SelectedModelId);
    SelectionSummary->SetText(FText::FromString(FString::Printf(
        TEXT("%s  /  %s  /  %s"),
        W ? *W->Name : TEXT("-"), L ? *L->Name : TEXT("pick a location"),
        M ? *M->Name : TEXT("-"))));
    if (TraverseButton) TraverseButton->SetIsEnabled(L != nullptr && M != nullptr);
}

void UAtlasSelectWidget::OnTraverseClicked()
{
    // Selections live on the GameInstance; TraverseGameMode reads them and
    // spawns streamer + pawn at the location origin.
    UGameplayStatics::OpenLevel(this, TEXT("TraverseMap"));
}

void UAtlasSelectWidget::OnCardClicked(FString ActionId)
{
    auto* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    FString Kind, Id;
    if (!ActionId.Split(TEXT(":"), &Kind, &Id)) return;
    if (Kind == TEXT("world")) { GI->SelectedWorldId = Id; GI->SelectedLocationId.Empty(); RebuildLocations(); }
    else if (Kind == TEXT("loc")) GI->SelectedLocationId = Id;
    else if (Kind == TEXT("model")) GI->SelectedModelId = Id;
    RefreshSummary();
}
