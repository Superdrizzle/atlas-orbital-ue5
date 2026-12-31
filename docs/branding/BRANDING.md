# Atlas Orbital UE5 — Branding

![Banner](banner.png)

**Direction (Caitlyn, 2026-12-31):** mesh terrain and mesh rover, semi-transparent.

The UE5 game identity is a **semi-transparent wire-mesh rover traversing
semi-transparent wire-mesh topographic terrain** — thin, elegant mesh in the
same spirit as the approved white wire-sphere Atlas Orbital splash. The hero
motif is the game's core loop: black fog-of-war on one side, a glowing scan
edge, and cyan mesh terrain revealed on the other, with hidden pins appearing
only inside revealed ground and an orbital ring + scan beam above (the
late-game orbital scanning unlock).

Tagline: **Exploring beyond. Scanning what's next.**
Descriptor: **Unreal Engine 5 · Orbital Scanning**

## Assets

| File | Use |
|---|---|
| `banner.png` (1600×640) | README header, store/hero banner |
| `social-banner.png` (1280×640) | GitHub social preview / OG image |
| `logo.png` (1024×1024) | Primary icon on Deep Space Navy |
| `logo-transparent.png` (1024×1024) | Icon over dark backgrounds / in-game UI |
| `logo.svg` | Crisp vector master of the icon |
| `brand-board.png` (1600×1100) | One-page brand sheet |
| `generate_branding.py` | Procedural source — regenerate all assets with `python3 generate_branding.py` |

## Palette

| Colour | Hex | Role |
|---|---|---|
| Deep Space Navy | `#050E24` | Backgrounds, space |
| Signal Cyan | `#00D9FF` | Mesh, scan edge, accents, "ORBITAL" |
| Scan White | `#F0F8FF` | Rover outlines, "ATLAS", highlights |
| Orbital Silver | `#AABED2` | Secondary text, far-side structure |
| Fog Black | `#000000` | Unscanned fog-of-war |

Same palette as Atlas Orbital Scanning — the UE5 game is a member of the
family, distinguished by the mesh rover/terrain motif.

## Type

- **Titles:** bold sans, ALL CAPS, wide tracking. "ATLAS" white, "ORBITAL" cyan.
- **Descriptor:** medium sans, caps, extra-wide tracking, Orbital Silver.
- **Tagline/body:** light sans, sentence case, Scan White.
- Rendered assets use Noto Sans / DejaVu Sans Light; Inter (the Atlas family
  face) is an equivalent substitute in-engine.

## Mesh motif rules

- **Thin mesh only.** Hairline lattice, never thick lines, never solid
  cartoon fills. Rover and terrain faces are semi-transparent cyan tints
  (roughly 10–25% opacity) with white/cyan edges.
- **Terrain is topographic:** lat/long lattice over real elevation shapes —
  hills, crater rim and bowl — never a flat grid pretending to be terrain.
- **Rover reads as a rover:** six wheels (near side detailed, far side
  fainter), rocker arms, mast with two camera eyes, robotic arm, RTG,
  deck antenna. Silhouette first, detail second.
- **Fog/reveal motif:** black unscanned ground, diagonal glowing scan edge,
  revealed cyan mesh. Pins only inside revealed ground — never in the fog.
- **Orbital element:** thin orbital ring + satellite + translucent scan beam
  = orbital scanning, the fastest, late-game unlock. Keep it small; the
  rover is the hero, the satellite is the promise.

## Logo usage

- Clear space: at least 10% of icon width on all sides.
- Minimum size: 64 px digital (mesh detail); below that use a plain cyan
  pin/diamond glyph instead of shrinking the rover.
- Navy or black backgrounds only. On imagery, use `logo-transparent.png`
  over a dark scrim.

## Do / Don't

- ✅ Cyan/white mesh on navy or black; black-to-revealed gradient; thin lines.
- ✅ Reuse the motif in-game: fog mask edge, scan radius ring, locked-vehicle
  silhouettes as dim mesh.
- ❌ Solid-filled rover, thick outlines, cartoon shading, drop shadows.
- ❌ New accent colours (no orange/pink) — world colour-coding in-game is
  UI-only and never enters the logo/banner.
- ❌ Pins, terrain detail, or hints inside the black fog.
- ❌ Stretch, recolour, or place the icon on light backgrounds.
