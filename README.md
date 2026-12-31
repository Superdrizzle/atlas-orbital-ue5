![Atlas Orbital — Unreal Engine 5](docs/branding/banner.png)

# Atlas Orbital — Unreal Engine 5

**Exploring beyond. Scanning what's next.**

UE5 port of Atlas Orbital. **You do the scanning.** Start with a rover on
a black map, traverse real topographic terrain, and reveal the world —
unlocking faster vehicles level by level until you earn orbital scanning,
the fastest of all.

**Status:** C++ project skeleton + data + tile pipeline. The source has
been reviewed and hardened for UE 5.3 (UHT/compile blockers, async tile
loading, tile centring, camera/terrain alignment, null guards), but it
has **not** been compiled or run in Unreal Editor here (this workspace
has no UE5 / GPU / Windows) — first open is on your PC, see
Docs/SETUP.md. Expect a few first-compile fixes. Sections marked
**Design** below are the game plan, not yet implemented; sections marked
**Implemented** exist in code today.

## The game (Design)

### Core loop
1. Pick a world and a starting location. The map starts **black**.
2. Drive your rover. Moving scans the ground around you and reveals it.
3. Revealed ground uncovers **hidden pinned locations** — drive to them
   and deep-scan to collect their Atlas info card.
4. Reach **80% of the map revealed** + collect the world's main pins to
   complete the level.
5. Completing a level unlocks a **better, faster-scanning vehicle** and
   lets you choose the next world. Repeat across all 9 worlds.
6. Finish the campaign to unlock orbital scanning everywhere, then keep
   going for 100%: every world fully revealed, every pin collected.

**Win/completion:** Campaign complete = all 9 levels at ≥80% with main
pins collected. Total Atlas % (worlds revealed + pins, averaged) is the
long-term score; 100% is optional completion, never required to progress.

### What a "level" is (design decision)
A level is **one world map** (Mars, Moon, … Titan, …). Real worlds are
planet-sized, so distances are compressed to game scale — a full map is
a few hours of driving, not years — while DEM **relative elevation stays
true**: mountains, craters and canyons keep their real shapes and
proportions. Pinned locations sit at their real relative latitude /
longitude. Reveal % = scanned cells ÷ total scannable cells on that
world's grid.

You may **start at any location** on the world. Once you choose, every
other location on that world is blacked out and inaccessible — no
fast-travel, no starting there — until you reveal **80% of the map**.
At 80% the other locations unlock as fast-travel / start points, and
the remaining 20% is optional completion. This keeps each level a real
expedition from one landing site instead of teleport-hopping.

### Fog of war
- Unscanned ground is **black** — no terrain, no pins, no hints.
- Your scan radius reveals topographic shading + satellite colour with a
  soft gradient edge, like a light moving over the map.
- Hidden pins appear **only** when your scan covers them.
- HUD shows world reveal %; minimap + full world map show revealed
  ground, collected pins, and your position — black everywhere else.

### Scanning mechanics
- **Passive scan:** moving reveals ground inside your scan radius.
  Faster vehicle = faster reveal; bigger radius = wider swath.
- **Deep scan:** stop near a pin and hold scan to collect it (takes a
  few seconds; better vehicles deep-scan faster).
- **Slope matters:** steep DEM terrain slows ground vehicles; some
  slopes need a better rover or a route around.
- **Battery:** driving + scanning drain battery; solar recharge while
  stationary in daylight (world-dependent, see modifiers). No combat,
  no death: battery empty = rescue tow back to your last revealed pin /
  checkpoint, keeping everything you revealed.
- Checkpoints: every collected main pin becomes a checkpoint/respawn.

### Vehicles & unlocks (Design)
You **must start with a rover**. Each completed level unlocks one better
vehicle that scans strictly faster. Locked vehicles show as silhouettes
in the selector with their unlock condition. Unlocked vehicles can be
used on any later world (and when revisiting earlier ones).

| Tier | Vehicle | Unlock | Scan speed | Radius | Trait |
|---|---|---|---|---|---|
| 0 | Atlas Rover Mk I | Starter | ×1.0 | Small | Reliable all-rounder |
| 1 | Spirit | Level 1 | ×1.3 | Small+ | Better traction on slopes |
| 2 | Opportunity | Level 2 | ×1.6 | Medium | Longer battery |
| 3 | Curiosity | Level 3 | ×2.0 | Medium+ | Deep-scans pins faster |
| 4 | Perseverance | Level 4 | ×2.5 | Large | Best ground rover; sample pins pay double |
| 5 | Ingenuity | Level 5 | ×3.5 | Large | Aerial: flies over slopes, reveals fast — but low battery and **cannot deep-scan pins** |
| 6 | Astronaut EVA / Apollo LM hop | Level 6 | ×4.0 | Large+ | Short hops between revealed pins; deep-scans anything |
| 7 | LRO (orbital) | Level 7 | ×6.0 | Huge swath | **Orbital scanning:** reveal from orbit in wide passes |
| 8 | MESSENGER (orbital) | Level 8 | ×8.0 | Huge+ | Faster orbital passes, wider swath |
| 9 | Cassini (orbital) | Level 9 / campaign | ×12.0 | Largest | Fastest scanner in the game |

**Orbital balance:** orbiters reveal terrain extremely fast, but pins
still need **ground confirmation** — an orbital pass marks a pin as
"detected," then any ground/aerial vehicle deep-scans it to collect.
That keeps rovers useful to the end instead of obsolete.

**InSight & Viking** aren't vehicles, so they unlock as equipment:
InSight = deployable scan-post (reveals a fixed circle around it,
placeable at checkpoints); Viking = relay station (extends battery
recharge + fast-travel to any revealed pin on that world). Both are
collectible models in Free Explore too.

### Pins & objectives
- **Main pins** (the world's Atlas locations): required for level
  completion; reward = info card + narration, checkpoint, Scan Data.
- **Sample pins:** collect for Scan Data; Perseverance bonus.
- **Photo pins:** reach the spot, photo mode framing earns Scan Data.
- **Audio pins:** unlock that location's real sounds/sonifications.
- Primary vs optional is always labelled once revealed; unrevealed pins
  give no marker, no distance hint — finding them is the game.

### Progression & economy
- **Scan Data** currency from revealing ground + pins.
- Upgrades (per vehicle class): battery, antenna (scan radius),
  traction (slope), scanner rate. Upgrades never outpace the next
  vehicle's base stats — unlocks stay the big jumps.
- World completion badges + Total Atlas % on the profile.
- **Save:** autosave on pin collect, checkpoint, and quit; manual save
  slots; reveal %, unlocks, upgrades and position all persist per world.

### World modifiers (light-touch, terrain always real)
| World | Modifier |
|---|---|
| Mars | Dust storms shrink scan radius until they pass |
| Moon | Long night: no solar recharge, headlights reveal a small circle |
| Mercury | Extreme heat/cold: battery drains faster on the day side |
| Venus | Heat timer: surface time limited, return to checkpoint to cool |
| Titan | Lakes/slow terrain; haze shortens view, scan unaffected |
| Enceladus | Ice: low traction, geyser plumes briefly boost reveal |
| Rhea | Very low gravity: longer hops, careful braking |
| Ceres | Low gravity + bright salt deposits = bonus Scan Data pins |
| Vesta | Steepest terrain; traction upgrades shine |

DEM gaps stay flat/logged, never invented — same rule as the app.

### Modes
- **Campaign:** the loop above, 9 levels, unlocks in order.
- **Free Explore / Atlas mode:** unlocked after campaign (or per world
  at 80%): all vehicles, full map revealed, browse every location and
  info card like the original Atlas app — no battery, no fog.
- **New Game+:** keep vehicles/upgrades, maps black again, faster
  reveal targets + bonus badges.
- **Photo mode:** pause, free camera, filters; photo pins hook in here.
- **Accessibility:** colourblind-safe pin colours + shapes, scan assist
  (slower battery drain / bigger radius), remappable controls, full
  gamepad support, subtitle/narration toggles.

## Flow (Implemented skeleton)
1. **SelectMap** — `AAtlasSelectGameMode` (project default game mode,
   UI-only: no pawn, mouse cursor, UI input mode) creates
   `UAtlasSelectWidget`. The widget builds a three-column layout in C++
   when no Blueprint asset is used, so the map works with zero UMG
   assets: world grid (9 worlds, colour-coded like the app) → location
   list (132 locations with real descriptions + facts imported from the
   Android app) → model selector (12 NASA models) → **Traverse** button.
   A Blueprint subclass (`WBP_AtlasSelect`) can replace the layout and
   bind the same named widgets.
2. **TraverseMap** — `ATraverseGameMode` (map World Settings override, or
   the `TraverseMode` game-mode alias used by the Traverse button) reads
   the three selections from `UAtlasGameInstance` (falling back to a
   valid default if launched directly), spawns `ATopoTileStreamer`
   centred on the location and `ATraversePawn` wearing the selected
   model. A movable directional light is spawned only if the map has
   none.
3. Drive: WASD / left stick, mouse / right stick orbit, wheel / triggers
   zoom. The model rides the DEM height + slope; new tiles stream in
   ahead and drop behind.

## Worlds & topographic sources (complete orbital scans)
Mars (MOLA 463 m/px) · Moon (LOLA) · Mercury (MESSENGER DEM) ·
Venus (Magellan) · Titan (Cassini SAR topo, partial — gaps flat, never
invented) · Rhea + Enceladus (Cassini DTM) · Ceres + Vesta (Dawn HAMO).
Pluto/Europa excluded: no complete scan, same rule as the app.

## Terrain streaming (Implemented)
`Scripts/fetch_dem_tiles.py` cuts a world's global DEM mosaic into
257×257 float32 heightmap tiles under `Content/Data/DEM/<world>/`
(staged into packaged builds by `Config/DefaultGame.ini`), tile (0,0)
centred on the location. `ATopoTileStreamer` keeps a 5×5 tile window
loaded around the player (async disk load with lifetime/staleness
guards, procedural mesh per tile with normals/tangents, true scale,
per-world vertical exaggeration + gravity). World X = east, Y = south,
Z = elevation; the tile-centring convention is shared by the script and
the streamer so adjacent tiles join seamlessly.
A real 5×5 Mars/Jezero extract (25 tiles, NASA MGS MOLA 463 m/px via
USGS Astrogeology) is bundled so Mars → Perseverance works before you
fetch anything; the extract is small, so tiles beyond it are flat.

## Models
Perseverance, Curiosity, Opportunity, Spirit, Ingenuity, InSight,
Viking, Apollo LM, Astronaut, LRO, MESSENGER, Cassini — NASA GLBs,
imported in-editor to `/Game/Models/<id>` (Docs/SETUP.md). Rovers/landers
drive on the surface; Ingenuity/orbiters hover. In Campaign they unlock
in the order in the vehicle table above (Design); Free Explore has all
of them from the start.

## UE5 implementation notes (Design → code)
- **Fog of war:** render-target mask texture per world (one texel per
  scan cell); pawn stamps its scan radius into the mask each tick;
  terrain material blends black → topo/satellite colour by mask;
  reveal % = white texels ÷ scannable texels (computed on a coarse
  readback, not every frame). Minimap/world map reuse the same mask.
- **Reveal tied to streaming:** mask is world-space and independent of
  DEM tiles, so tiles can stream/drop without losing revealed ground;
  pin visibility checks mask value at the pin's lat/long.
- **DataTables:** vehicles (tier, scan speed/radius, battery, trait,
  unlock level), locations/pins (world, lat/long, type, reward),
  upgrades — generated from `Content/Data/worlds.json` / `models.json`
  so the Android app stays the single source of truth.
- **SaveGame:** unlocks, per-world mask (compressed), reveal %, pins,
  upgrades, Scan Data, position/checkpoint.
- **Orbital pawn:** high-altitude pawn, wide swath stamp into the mask,
  ground-confirmation flag on pins it detects.
- **Milestones, in order:** ① compile + drive one world (MVP) →
  ② fog mask + reveal % + HUD → ③ pins + deep scan + checkpoints →
  ④ battery/rescue → ⑤ vehicle unlocks + selector locks → ⑥ economy/
  upgrades + save → ⑦ world modifiers → ⑧ orbital tier → ⑨ modes
  (Free Explore, NG+, photo) + accessibility pass.

## Layout
- `Source/AtlasOrbitalUE5/Core` — types, GameInstance catalogue,
  `ATraverseGameMode`, `AAtlasSelectGameMode`
- `Source/AtlasOrbitalUE5/Terrain` — DEM tile streamer
- `Source/AtlasOrbitalUE5/Player` — traverse pawn
- `Source/AtlasOrbitalUE5/UI` — selection widget + card button
- `Content/Data/worlds.json`, `models.json` — generated by
  `Scripts/import_atlas.py` from the Android app (single source of truth)
- `Content/Data/DEM/<world>/` — streamed DEM tiles (sample Mars/Jezero
  tiles bundled; everything else generated by the script)
- `Scripts/fetch_dem_tiles.py` — DEM mosaic → streamed tiles
- `Docs/SETUP.md`, `Docs/BLUEPRINTS.md`
- `docs/branding/` — mesh terrain + mesh rover branding (banner, logo,
  social banner, brand board, guidelines in `docs/branding/BRANDING.md`)

<img src="docs/branding/logo.png" alt="Atlas Orbital UE5 icon — mesh rover on mesh terrain" width="320">

Atlas Orbital Scanning · Exploring beyond. Scanning what's next.
