# Setup (UE 5.3+)

1. Install Unreal Engine 5.3+ with C++ toolchain (Visual Studio 2022,
   "Game development with C++").
2. Right-click `AtlasOrbitalUE5.uproject` → Generate Visual Studio
   project files → build `AtlasOrbitalUE5` (Development Editor).
   The source has been hardened for UE 5.3 but not compiled in this
   workspace — fix/report any remaining compiler errors as they come.
3. Plugins: `ProceduralMeshComponent` and `ModelingToolsEditorMode` are
   enabled in the `.uproject`. glTF import is built into UE 5.3
   (Interchange), so no extra glTF plugin is needed.
4. Create two maps in `Content/Maps`:
   - `SelectMap` — **empty level, nothing else required.** The project
     default game mode is now `AtlasSelectGameMode`, which creates
     `UAtlasSelectWidget` for you, shows the mouse cursor and switches
     to UI-only input. The widget builds its own three-column layout in
     C++ (worlds / locations + description / models), so it works with
     no Blueprint assets. See BLUEPRINTS.md if you want to restyle it
     with a `WBP_AtlasSelect` subclass.
   - `TraverseMap` — empty level (optionally add SkyAtmosphere /
     SkyLight / ExponentialHeightFog / post process for looks). No
     floor or PlayerStart needed: `ATraverseGameMode` spawns the DEM
     streamer, the pawn and (if the map has none) a movable
     directional light. Set World Settings → Game Mode Override =
     `TraverseGameMode`. The Traverse button also opens the map with
     `?game=TraverseMode` (a game-mode alias defined in
     `Config/DefaultEngine.ini`), so it works even without the override.
5. Import models: download each GLB from `Content/Data/models.json`
   (`glbUrl`), drag into `Content/Models`, name the StaticMesh exactly
   the model `id` (perseverance, curiosity, ... cassini). Set scale in
   models.json if a model imports at the wrong size (NASA GLBs are
   usually metres; UE is centimetres — check Perseverance ≈ 3 m long).
   A missing mesh only logs a warning; the game still runs without it.
6. Fetch terrain for a location (a real 5×5 Mars/Jezero sample is
   already in `Content/Data/DEM/mars/`):
   ```
   pip install rasterio numpy
   python Scripts/fetch_dem_tiles.py --world mars --lat 18.4447 --lon 77.4508 \
       --dem https://asc-pds-services.s3.us-west-2.amazonaws.com/mosaic/Mars_MGS_MOLA_DEM_mosaic_463m.tif \
       --radius-tiles 6 --source "NASA MGS MOLA DEM mosaic 463 m/px (USGS Astrogeology)"
   ```
   Tiles are written to `Content/Data/DEM/<world>/<tileX>_<tileY>.f32`
   (+ `.json` sidecar). Tile (0,0) is centred on the chosen location;
   X runs east, Y runs south. Other DEM mosaics: USGS Astrogeology
   (astrogeology.usgs.gov) / NASA PDS. Titan/Rhea/Enceladus USGS
   products are west-positive: add `--west-positive`.
   `Config/DefaultGame.ini` stages `Content/Data` into packaged builds
   as loose UFS files so tiles and catalogues are found in shipping.
7. Play SelectMap → pick world, location and model → Traverse. Drive
   with WASD / left stick, orbit with mouse / right stick, zoom with
   wheel / triggers.

## Data
`Content/Data/worlds.json` is generated from the Android Atlas apps'
`places.js` by `Scripts/import_atlas.py` (132 locations with subtitle,
category, type, tag, full description, facts and keywords). The script
takes the asset folder as an optional argument:
`python Scripts/import_atlas.py /path/to/atlas/assets`.

## Known gaps / honest limits
- Not compiled/run yet in this workspace (no UE5 here).
- Maps (`SelectMap`, `TraverseMap`) are binary `.umap` assets and must
  be created once in the editor; they are intentionally not in git.
- DEM resolution is the orbital scan's (Mars 463 m/px): terrain is real
  but smooth at rover scale. Vertical exaggeration per world in
  worlds.json / streamer if you want drama over truth.
- Partial scans (Titan, Rhea) have flat gap tiles, logged in sidecars.
- Only the bundled Mars/Jezero 5×5 tiles exist out of the box; other
  worlds/locations show flat terrain until you run `fetch_dem_tiles.py`.
- No wheel articulation / physics suspension yet: model follows DEM
  height + slope kinematically; fog of war, pins, scanning and vehicle
  unlocks are still Design-only (see README).
- Narration/high-res galleries from the app are not ported yet;
  descriptions + hero URLs are in worlds.json for the location card.
