# Setup (UE 5.3+)

1. Install Unreal Engine 5.3+ with C++ toolchain (Visual Studio 2022,
   "Game development with C++").
2. Right-click `AtlasOrbitalUE5.uproject` → Generate Visual Studio
   project files → build `AtlasOrbitalUE5` (Development Editor).
   First compile has not been verified — fix/report errors as they come.
3. Enable plugins if prompted: ProceduralMeshComponent, glTFImporter.
4. Create two maps in `Content/Maps`:
   - `SelectMap` — empty level + a Blueprint actor that creates
     `WBP_AtlasSelect` (subclass of `UAtlasSelectWidget`) and adds it to
     viewport. Named widgets: WorldBox, LocationBox, ModelBox
     (VerticalBoxes in ScrollBoxes), SelectionSummary (TextBlock),
     TraverseButton (Button). See BLUEPRINTS.md.
   - `TraverseMap` — DirectionalLight + SkyAtmosphere + SkyLight +
     fog; GameMode override = `TraverseGameMode`. No floor needed:
     the DEM streamer is the ground.
5. Import models: download each GLB from `Content/Data/models.json`
   (`glbUrl`), drag into `Content/Models`, name the StaticMesh exactly
   the model `id` (perseverance, curiosity, ... cassini). Set scale in
   models.json if a model imports at the wrong size (NASA GLBs are
   usually metres; UE is centimetres — check Perseverance ≈ 3 m long).
6. Fetch terrain for a location (Mars/Jezero sample tiles included):
   ```
   pip install rasterio numpy
   python Scripts/fetch_dem_tiles.py --world mars --lat 18.4447 --lon 77.4508 \
       --dem Mars_MGS_MOLA_DEM_mosaic_global_463m.tif --radius-tiles 6
   ```
   DEM mosaics: USGS Astrogeology (astrogeology.usgs.gov) / NASA PDS.
   Titan/Rhea/Enceladus USGS products are west-positive: add
   `--west-positive`.
7. Play SelectMap → Mars → Perseverance → Perseverance model → Traverse.

## Known gaps / honest limits
- Not compiled/run yet (no UE5 in the build workspace).
- DEM resolution is the orbital scan's (Mars 463 m/px): terrain is real
  but smooth at rover scale. Vertical exaggeration per world in
  worlds.json / streamer if you want drama over truth.
- Partial scans (Titan, Rhea) have flat gap tiles, logged in sidecars.
- No wheel articulation / physics suspension yet: model follows DEM
  height + slope kinematically.
- Narration/high-res galleries from the app are not ported yet;
  descriptions + hero URLs are in worlds.json for the location card.
