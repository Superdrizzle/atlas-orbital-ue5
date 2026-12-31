#include "AtlasSelectGameMode.h"
#include "Core/AtlasTypes.h"
#include "UI/AtlasSelectWidget.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

AAtlasSelectGameMode::AAtlasSelectGameMode()
{
    // UI-only map: no pawn; the selection widget drives everything.
    DefaultPawnClass = nullptr;
    SelectWidgetClass = UAtlasSelectWidget::StaticClass();
}

void AAtlasSelectGameMode::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();
    APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
    if (!PC)
    {
        UE_LOG(LogAtlas, Error, TEXT("Atlas Select: no PlayerController - cannot show the selection UI"));
        return;
    }

    UClass* WidgetClass = SelectWidgetClass.Get();
    if (!WidgetClass) WidgetClass = UAtlasSelectWidget::StaticClass();
    SelectWidget = CreateWidget<UAtlasSelectWidget>(PC, TSubclassOf<UUserWidget>(WidgetClass));
    if (!SelectWidget)
    {
        UE_LOG(LogAtlas, Error, TEXT("Atlas Select: failed to create the selection widget"));
        return;
    }
    SelectWidget->AddToViewport(0);

    PC->SetShowMouseCursor(true);
    PC->bEnableClickEvents = true;
    PC->bEnableMouseOverEvents = true;
    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(SelectWidget->TakeWidget());
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(InputMode);
}
