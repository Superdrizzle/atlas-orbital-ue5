#include "AtlasCardButton.h"
void UAtlasCardButton::NativeConstruct()
{
    Super::NativeConstruct();
    OnClicked.AddDynamic(this, &UAtlasCardButton::HandleClicked);
}
