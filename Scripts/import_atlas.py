#!/usr/bin/env python3
"""Regenerate Content/Data/worlds.json + models.json from the Android
Atlas Orbital assets (single source of truth for locations/descriptions).

Usage: python3 Scripts/import_atlas.py [path-to-atlas-all-src/assets]
Default: ../atlas-all-src/app/src/main/assets
"""
import json, re, sys
from pathlib import Path

ASSETS = Path(sys.argv[1]) if len(sys.argv) > 1 else \
    Path(__file__).resolve().parents[2] / "atlas-all-src/app/src/main/assets"
OUT = Path(__file__).resolve().parents[1] / "Content/Data"

# id, name, accent, radius km, gravity cm/s2, DEM credit, DEM m/px (global mosaic)
WORLDS = [
 ("mars","Mars","#E4572E",3389.5,371,"NASA MGS MOLA DEM mosaic (USGS Astrogeology)",463),
 ("moon","Moon","#C0C8D4",1737.4,162,"NASA LRO LOLA DEM (USGS Astrogeology)",118),
 ("mercury","Mercury","#B08D57",2439.7,370,"NASA MESSENGER global DEM (USGS Astrogeology)",665),
 ("venus","Venus","#E8A33D",6051.8,887,"NASA Magellan altimetry / C3-MDIR (USGS)",4641),
 ("titan","Titan","#E07B2A",2574.7,135,"Cassini SAR/altimetry topography (USGS, ~95-97% coverage, gaps flat)",1000),
 ("rhea","Rhea","#A8C8E8",763.8,26,"Cassini ISS DTM mosaic (USGS, gaps flat)",500),
 ("enceladus","Enceladus","#35D3E8",252.1,11,"Cassini ISS global DTM, Schenk & McKinnon 2024 (USGS)",200),
 ("ceres","Ceres","#7FB3A3",469.7,27,"NASA Dawn FC HAMO DTM (USGS)",140),
 ("vesta","Vesta","#C08A4A",262.7,22,"NASA Dawn FC HAMO DTM (USGS)",60),
]
# Android folder name per world id
FOLDER = {"mars":"mars","moon":"moon","mercury":"mercury","venus":"venus",
          "titan":"titan","rhea":"rhea","enceladus":"enceladus",
          "ceres":"ceres","vesta":"vesta"}

def fold_lon(lon):
    while lon > 180: lon -= 360
    while lon <= -180: lon += 360
    return lon

def parse_places(folder):
    text = (ASSETS / folder / "js/places.js").read_text(errors="ignore")
    places = []
    # Each place object carries id/name before lat/lng in these files.
    pat = r'"?id"?\s*:\s*[\'"]([^\'"]+)[\'"].*?"?name"?\s*:\s*[\'"]([^\'"]+)[\'"].*?"?lat"?\s*:\s*(-?[\d.]+),\s*"?lng"?\s*:\s*(-?[\d.]+)'
    for m in re.finditer(pat, text, re.S):
        pid, name, lat, lng = m.groups()
        if any(p["id"] == pid for p in places):
            continue
        places.append({"id": pid, "name": name, "lat": float(lat),
                       "lon": fold_lon(float(lng)),
                       "description": "", "heroImageUrl": ""})
    return places

def main():
    worlds = []
    for wid, name, accent, radius, grav, dem, mpp in WORLDS:
        locs = parse_places(FOLDER[wid])
        print(f"{name}: {len(locs)} locations")
        worlds.append({"id": wid, "name": name, "accent": accent,
                       "radiusKm": radius, "gravityCmS2": grav,
                       "demSource": dem, "demTileRoot": f"Data/DEM/{wid}",
                       "metersPerPixel": mpp, "locations": locs})
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "worlds.json").write_text(json.dumps({"worlds": worlds}, indent=1))
    print("wrote", OUT / "worlds.json")

    # Models: parse the Rovers page (real photo + NASA GLB per model).
    html = (ASSETS / "rovers/index.html").read_text(errors="ignore")
    bases = dict(re.findall(r"var ([ALM])='([^']+)'", html))
    drive = {"Ingenuity": False, "LRO": False, "MESSENGER": False, "Cassini": False}
    models = []
    for name, sub, img, var, glb in re.findall(
            r"\{name:'([^']+)',sub:'([^']+)',icon:'[^']*',img:'([^']+)',color:'[^']+',src:([ALM])\+'([^']+)'\}", html):
        mid = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")
        models.append({"id": mid, "name": name, "world": "any",
                       "glbUrl": bases[var] + glb, "imageUrl": img,
                       "meshPath": f"/Game/Models/{mid}.{mid}",
                       "scale": 1.0, "groundOffsetCm": 0,
                       "canDrive": drive.get(name, True)})
    models.append({"id": "cassini", "name": "Cassini", "world": "titan",
                   "glbUrl": "https://assets.science.nasa.gov/content/dam/science/psd/solar/2023/09/c/Cassini.glb",
                   "imageUrl": "", "meshPath": "/Game/Models/cassini.cassini",
                   "scale": 1.0, "groundOffsetCm": 0, "canDrive": False})
    (OUT / "models.json").write_text(json.dumps({"models": models}, indent=1))
    print(f"wrote models.json: {len(models)} models")

if __name__ == "__main__":
    main()
