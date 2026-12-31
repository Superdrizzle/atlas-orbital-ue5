#include "AtlasSelectWidget.h"
#include "AtlasCardButton.h"
#include "Core/AtlasGameInstance.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

void UAtlasSelectWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    // For a Blueprint subclass the WidgetTree already has a root from the
    // Blueprint; for the pure C++ class it is empty, so build the layout now
    // (before RebuildWidget() builds the Slate tree).
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        BuildDefaultLayout();
    }
}

void UAtlasSelectWidget::NativeConstruct()
{
    Super::NativeConstruct();
    // Fallback: some creation paths skip NativeOnInitialized; make sure the
    // layout still exists before binding/populating.
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        BuildDefaultLayout();
    }
    if (TraverseButton)
    {
        TraverseButton->OnClicked.AddUniqueDynamic(this, &UAtlasSelectWidget::OnTraverseClicked);
    }
    if (LocationDescription)
    {
        LocationDescription->SetAutoWrapText(true);
    }
    RebuildWorlds();
    RebuildLocations();
    RebuildModels();
    RefreshSummary();
}

void UAtlasSelectWidget::BuildDefaultLayout()
{
    if (!WidgetTree || WidgetTree->RootWidget) return;

    auto MakeText = [this](const FString& Text, float FontSize, const FLinearColor& Color) -> UTextBlock*
    {
        UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>();
        T->SetText(FText::FromString(Text));
        T->SetColorAndOpacity(FSlateColor(Color));
        FSlateFontInfo Font = T->GetFont();
        Font.Size = static_cast<decltype(Font.Size)>(FontSize);
        T->SetFont(Font);
        T->SetAutoWrapText(true);
        return T;
    };

    UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Root;

    UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>();
    Backdrop->SetBrushColor(FLinearColor(0.02f, 0.025f, 0.045f, 1.f));
    Backdrop->SetPadding(FMargin(24.f));
    if (UCanvasPanelSlot* RootSlot = Root->AddChildToCanvas(Backdrop))
    {
        RootSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
        RootSlot->SetOffsets(FMargin(0.f));
    }

    UVerticalBox* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
    Backdrop->SetContent(Layout);

    Layout->AddChildToVerticalBox(MakeText(
        TEXT("ATLAS ORBITAL  -  SELECT DESTINATION"), 24.f, FLinearColor(0.92f, 0.95f, 1.f)));

    SelectionSummary = MakeText(TEXT("..."), 15.f, FLinearColor(0.7f, 0.85f, 0.75f));
    if (UVerticalBoxSlot* SummarySlot = Layout->AddChildToVerticalBox(SelectionSummary))
    {
        SummarySlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
    }

    UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>();
    if (UVerticalBoxSlot* ColumnsSlot = Layout->AddChildToVerticalBox(Columns))
    {
        ColumnsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        ColumnsSlot->SetPadding(FMargin(0.f, 14.f, 0.f, 10.f));
    }

    auto AddColumn = [this, Columns, &MakeText](const TCHAR* Title, UVerticalBox*& OutList)
    {
        UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
        if (UHorizontalBoxSlot* ColSlot = Columns->AddChildToHorizontalBox(Column))
        {
            ColSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            ColSlot->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
        }
        Column->AddChildToVerticalBox(MakeText(Title, 16.f, FLinearColor(0.55f, 0.72f, 0.95f)));
        UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
        if (UVerticalBoxSlot* ScrollSlot = Column->AddChildToVerticalBox(Scroll))
        {
            ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        }
        OutList = WidgetTree->ConstructWidget<UVerticalBox>();
        Scroll->AddChild(OutList);
    };
    AddColumn(TEXT("WORLD"), WorldBox);
    AddColumn(TEXT("LOCATION"), LocationBox);
    AddColumn(TEXT("MODEL"), ModelBox);

    LocationDescription = MakeText(TEXT("Select a world and a location."), 13.f,
        FLinearColor(0.85f, 0.88f, 0.92f));
    UScrollBox* DescriptionScroll = WidgetTree->ConstructWidget<UScrollBox>();
    DescriptionScroll->AddChild(LocationDescription);
    USizeBox* DescriptionBox = WidgetTree->ConstructWidget<USizeBox>();
    DescriptionBox->SetHeightOverride(130.f);
    DescriptionBox->SetContent(DescriptionScroll);
    if (UVerticalBoxSlot* DescSlot = Layout->AddChildToVerticalBox(DescriptionBox))
    {
        DescSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 10.f));
    }

    TraverseButton = WidgetTree->ConstructWidget<UButton>();
    TraverseButton->SetBackgroundColor(FLinearColor(0.09f, 0.42f, 0.30f, 1.f));
    TraverseButton->AddChild(MakeText(TEXT("TRAVERSE  >"), 18.f, FLinearColor::White));
    TraverseButton->SetIsEnabled(false);
    Layout->AddChildToVerticalBox(TraverseButton);
}

UAtlasCardButton* UAtlasSelectWidget::MakeCard(const FString& Label, FLinearColor Accent,
                                               const FString& ActionId, bool bSelected)
{
    UAtlasCardButton* B = NewObject<UAtlasCardButton>(this);
    B->ActionId = ActionId;
    const float Bright = bSelected ? 1.0f : 0.55f;
    B->SetBackgroundColor(FLinearColor(Accent.R * Bright, Accent.G * Bright, Accent.B * Bright, 1.f));

    UTextBlock* T = NewObject<UTextBlock>(B);
    T->SetText(FText::FromString((bSelected ? TEXT("> ") : TEXT("  ")) + Label));
    T->SetColorAndOpacity(FSlateColor(FLinearColor::White));
    FSlateFontInfo Font = T->GetFont();
    Font.Size = static_cast<decltype(Font.Size)>(bSelected ? 15.f : 14.f);
    T->SetFont(Font);
    B->AddChild(T);

    // UButton has no NativeConstruct(), so bind both clicks here at creation.
    B->OnClicked.AddUniqueDynamic(B, &UAtlasCardButton::HandleClicked);
    B->OnCardClicked.AddUniqueDynamic(this, &UAtlasSelectWidget::OnCardClicked);
    return B;
}

void UAtlasSelectWidget::RebuildWorlds()
{
    if (!WorldBox) return;
    WorldBox->ClearChildren();
    UAtlasGameInstance* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    if (!GI) return;
    for (const FAtlasWorld& W : GI->Worlds)
    {
        UAtlasCardButton* Card = MakeCard(W.Name, W.Accent, TEXT("world:") + W.Id,
            W.Id == GI->SelectedWorldId);
        if (UVerticalBoxSlot* Slot = WorldBox->AddChildToVerticalBox(Card))
        {
            Slot->SetPadding(FMargin(0.f, 3.f));
        }
    }
}

void UAtlasSelectWidget::RebuildLocations()
{
    if (!LocationBox) return;
    LocationBox->ClearChildren();
    UAtlasGameInstance* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    if (!GI) return;
    const FAtlasWorld* W = GI->FindWorld(GI->SelectedWorldId);
    if (!W) return;
    for (const FAtlasLocation& L : W->Locations)
    {
        UAtlasCardButton* Card = MakeCard(L.Name, W->Accent, TEXT("loc:") + L.Id,
            L.Id == GI->SelectedLocationId);
        if (UVerticalBoxSlot* Slot = LocationBox->AddChildToVerticalBox(Card))
        {
            Slot->SetPadding(FMargin(0.f, 3.f));
        }
    }
}

void UAtlasSelectWidget::RebuildModels()
{
    if (!ModelBox) return;
    ModelBox->ClearChildren();
    UAtlasGameInstance* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    if (!GI) return;
    for (const FAtlasModel& M : GI->Models)
    {
        UAtlasCardButton* Card = MakeCard(M.Name, FLinearColor(0.16f, 0.32f, 0.62f),
            TEXT("model:") + M.Id, M.Id == GI->SelectedModelId);
        if (UVerticalBoxSlot* Slot = ModelBox->AddChildToVerticalBox(Card))
        {
            Slot->SetPadding(FMargin(0.f, 3.f));
        }
    }
}

void UAtlasSelectWidget::RefreshSummary()
{
    UAtlasGameInstance* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    if (!GI)
    {
        if (SelectionSummary)
            SelectionSummary->SetText(FText::FromString(TEXT("Atlas catalogue not loaded")));
        if (TraverseButton) TraverseButton->SetIsEnabled(false);
        return;
    }
    const FAtlasWorld* W = GI->FindWorld(GI->SelectedWorldId);
    const FAtlasLocation* L = GI->FindLocation(GI->SelectedWorldId, GI->SelectedLocationId);
    const FAtlasModel* M = GI->FindModel(GI->SelectedModelId);
    if (SelectionSummary)
    {
        SelectionSummary->SetText(FText::FromString(FString::Printf(
            TEXT("%s  /  %s  /  %s"),
            W ? *W->Name : TEXT("-"),
            L ? *L->Name : TEXT("pick a location"),
            M ? *M->Name : TEXT("-"))));
    }
    if (TraverseButton)
    {
        TraverseButton->SetIsEnabled(W != nullptr && L != nullptr && M != nullptr);
    }
    if (LocationDescription)
    {
        if (L)
        {
            FString Info = L->Subtitle.IsEmpty() ? FString() : (L->Subtitle + TEXT("\n"));
            Info += L->Description;
            if (L->Facts.Num() > 0)
            {
                Info += TEXT("\n");
                for (const FAtlasFact& F : L->Facts)
                {
                    Info += FString::Printf(TEXT("\n%s: %s"), *F.Key, *F.Value);
                }
            }
            if (Info.TrimStartAndEnd().IsEmpty())
            {
                Info = L->Name;
            }
            LocationDescription->SetText(FText::FromString(Info));
        }
        else
        {
            LocationDescription->SetText(FText::FromString(TEXT("Select a world and a location.")));
        }
    }
}

void UAtlasSelectWidget::OnTraverseClicked()
{
    // Selections live on the GameInstance; TraverseGameMode reads them and
    // spawns the streamer + pawn at the location origin.
    UAtlasGameInstance* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    if (!GI) return;
    GI->EnsureSelectionIsValid();
    if (!GI->FindWorld(GI->SelectedWorldId) ||
        !GI->FindLocation(GI->SelectedWorldId, GI->SelectedLocationId) ||
        !GI->FindModel(GI->SelectedModelId))
    {
        RefreshSummary();
        return;
    }
    // The "game=" option resolves the GameModeClassAliases entry from
    // DefaultEngine.ini, so TraverseMap uses ATraverseGameMode even if the
    // map's World Settings have no GameMode Override set.
    UGameplayStatics::OpenLevel(this, FName(TEXT("TraverseMap")), true,
        TEXT("game=TraverseMode"));
}

void UAtlasSelectWidget::OnCardClicked(FString ActionId)
{
    UAtlasGameInstance* GI = Cast<UAtlasGameInstance>(GetGameInstance());
    if (!GI) return;
    FString Kind, Id;
    if (!ActionId.Split(TEXT(":"), &Kind, &Id)) return;
    if (Kind == TEXT("world"))
    {
        GI->SelectedWorldId = Id;
        GI->SelectedLocationId.Empty();
    }
    else if (Kind == TEXT("loc"))
    {
        GI->SelectedLocationId = Id;
    }
    else if (Kind == TEXT("model"))
    {
        GI->SelectedModelId = Id;
    }
    GI->EnsureSelectionIsValid();
    RebuildWorlds();
    RebuildLocations();
    RebuildModels();
    RefreshSummary();
}
