# Blueprint wiring

Everything gameplay-critical is C++; Blueprints are presentation.

## WBP_AtlasSelect (parent: AtlasSelectWidget)
Canvas → HorizontalBox with three ScrollBox columns + bottom bar:
- Column 1 header "WORLD", VerticalBox named **WorldBox**
- Column 2 header "LOCATION", VerticalBox named **LocationBox**
- Column 3 header "MODEL", VerticalBox named **ModelBox**
- Bottom: TextBlock **SelectionSummary**, Button **TraverseButton**
  with child TextBlock "▶ Traverse"
Cards are created in C++ (colour-coded per world). To make them look
like the app (planet disc + lat/long lattice, rover photos), replace
`MakeCard` styling with a card widget using the JSON `imageUrl` /
hero images — selection ids already flow through `OnCardClicked`.

## BP_SelectMap actor
Event BeginPlay → Create Widget (WBP_AtlasSelect) → Add to Viewport →
Set Input Mode UI Only + Show Mouse Cursor.

## TraverseMap
- World Settings → GameMode Override: TraverseGameMode
- DirectionalLight (sun), SkyAtmosphere, SkyLight, ExponentialHeightFog
  tinted per world if desired (Mars butterscotch, Titan orange haze,
  Venus amber, icy moons pale blue — match worlds.json accents).
- Optional: PostProcessVolume, and a HUD widget reading
  GameInstance selections + streamer tile count.

## Tuning (Details panel)
- ATopoTileStreamer: ViewRadiusTiles (2 = 5×5), MeshStep (LOD),
  TerrainMaterial (world-coloured, slope-blended).
- ATraversePawn: DriveSpeedCmS, TurnRateDegS, HoverHeightCm.
