# Blueprint wiring

Everything gameplay-critical is C++; Blueprints are optional presentation.

## No-Blueprint default (works out of the box)
- `AAtlasSelectGameMode` (project default game mode) creates
  `UAtlasSelectWidget` directly, adds it to the viewport, shows the
  cursor and sets UI-only input. Nothing to wire.
- `UAtlasSelectWidget::NativeOnInitialized` builds a three-column layout
  in C++ (worlds / locations / models + summary, description panel and
  Traverse button) when the widget tree has no root, so `SelectMap` can
  be a completely empty level.
- `ATraverseGameMode` in `TraverseMap` spawns the streamer, pawn and a
  movable directional light (only if the map has none).

## WBP_AtlasSelect (optional, parent: AtlasSelectWidget)
If you want a designed layout, create a Widget Blueprint subclass of
`UAtlasSelectWidget`. Because the Blueprint supplies a root widget, the
C++ fallback layout is skipped. Name the widgets exactly:

- **WorldBox** — VerticalBox (in a ScrollBox)
- **LocationBox** — VerticalBox (in a ScrollBox)
- **ModelBox** — VerticalBox (in a ScrollBox)
- **SelectionSummary** — TextBlock
- **LocationDescription** — TextBlock (auto-wrap; put it in a ScrollBox)
- **TraverseButton** — Button with a child TextBlock

All are `BindWidgetOptional`: omit any you don't want. Cards are created
in C++ (`UAtlasCardButton`, colour-coded per world; selected card is
brighter and prefixed with `>`). To make them look like the app (planet
disc + lat/long lattice, rover photos), replace `MakeCard` styling with
a card widget using `imageUrl` / hero images — selection ids already flow
through `OnCardClicked`.

To use the Blueprint in `SelectMap`: either set
`AAtlasSelectGameMode::SelectWidgetClass` (the game mode is C++, so use
a Blueprint subclass of the game mode with that property set to
`WBP_AtlasSelect`), or spawn it from a level Blueprint and skip the
built-in one.

## TraverseMap
- World Settings → GameMode Override: `TraverseGameMode` (the Traverse
  button also passes the `TraverseMode` game-mode alias as a fallback).
- Optional: DirectionalLight (sun), SkyAtmosphere, SkyLight,
  ExponentialHeightFog tinted per world (Mars butterscotch, Titan
  orange haze, Venus amber, icy moons pale blue — match worlds.json
  accents), PostProcessVolume. Without any light the game mode adds a
  movable sun. No PlayerStart or floor is required.

## Tuning (Details panel / class defaults)
- `ATopoTileStreamer`: `TileSize` (257), `ViewRadiusTiles` (2 = 5×5),
  `MeshStep` (LOD), `TerrainMaterial` (world-coloured, slope-blended).
- `ATraversePawn`: `DriveSpeedCmS`, `TurnRateDegS`, `HoverHeightCm`,
  `MinPitchDeg` / `MaxPitchDeg`.
- Input axes (`Config/DefaultInput.ini`): `AtlasThrottle`,
  `AtlasSteering`, `AtlasLookYaw`, `AtlasLookPitch`, `AtlasZoom`
  (keyboard+mouse and gamepad bindings already mapped).
