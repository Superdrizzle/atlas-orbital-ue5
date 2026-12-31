#!/usr/bin/env python3
"""Regenerate Content/Data/worlds.json (+ models.json) from the Atlas app
assets (single source of truth for locations, descriptions, facts and models).

Usage: python3 Scripts/import_atlas.py [path-to-atlas-assets]
Default: ../atlas-all-src/app/src/main/assets  (or ../atlas-orbital/app/src/main/assets)

The app assets live under  <assets>/<world>/js/places.js  and  <assets>/rovers/index.html.
Only plain JS literals are parsed (no JS engine needed).
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if len(sys.argv) > 1:
    ASSETS = Path(sys.argv[1])
else:
    _candidates = [
        ROOT.parent / "atlas-all-src/app/src/main/assets",
        ROOT.parent / "atlas-orbital/app/src/main/assets",
    ]
    ASSETS = next((p for p in _candidates if p.is_dir()), _candidates[0])
OUT = ROOT / "Content/Data"

# id, name, accent, radius km, gravity cm/s2, DEM credit, DEM m/px (global mosaic)
WORLDS = [
    ("mars", "Mars", "#E4572E", 3389.5, 371, "NASA MGS MOLA DEM mosaic (USGS Astrogeology)", 463),
    ("moon", "Moon", "#C0C8D4", 1737.4, 162, "NASA LRO LOLA DEM (USGS Astrogeology)", 118),
    ("mercury", "Mercury", "#B08D57", 2439.7, 370, "NASA MESSENGER global DEM (USGS Astrogeology)", 665),
    ("venus", "Venus", "#E8A33D", 6051.8, 887, "NASA Magellan altimetry / C3-MDIR (USGS)", 4641),
    ("titan", "Titan", "#E07B2A", 2574.7, 135, "Cassini SAR/altimetry topography (USGS, ~95-97% coverage, gaps flat)", 1000),
    ("rhea", "Rhea", "#A8C8E8", 763.8, 26, "Cassini ISS DTM mosaic (USGS, gaps flat)", 500),
    ("enceladus", "Enceladus", "#35D3E8", 252.1, 11, "Cassini ISS global DTM, Schenk & McKinnon 2024 (USGS)", 200),
    ("ceres", "Ceres", "#7FB3A3", 469.7, 27, "NASA Dawn FC HAMO DTM (USGS)", 140),
    ("vesta", "Vesta", "#C08A4A", 262.7, 22, "NASA Dawn FC HAMO DTM (USGS)", 60),
]


def fold_lon(lon):
    while lon > 180:
        lon -= 360
    while lon <= -180:
        lon += 360
    return lon


# --------------------------------------------------------------------------
# Tiny parser for the plain JS literals used by the apps' places.js files.
# Supports objects (quoted or bare keys), arrays, '...' / "..." strings with
# escapes, numbers, true/false/null and comments. No expressions/functions.
# --------------------------------------------------------------------------
class JSLiteralParser:
    _NUMBER = re.compile(r"-?(?:0[xX][0-9a-fA-F]+|\d+(?:\.\d*)?(?:[eE][+-]?\d+)?|\.\d+(?:[eE][+-]?\d+)?)")
    _IDENT = re.compile(r"[A-Za-z_$][A-Za-z0-9_$]*")

    def __init__(self, text, pos=0):
        self.s = text
        self.i = pos

    def _ws(self):
        s, n = self.s, len(self.s)
        while self.i < n:
            c = s[self.i]
            if c in " \t\r\n":
                self.i += 1
            elif s.startswith("//", self.i):
                j = s.find("\n", self.i)
                self.i = n if j < 0 else j + 1
            elif s.startswith("/*", self.i):
                j = s.find("*/", self.i + 2)
                self.i = n if j < 0 else j + 2
            else:
                break

    def parse_value(self):
        self._ws()
        s, i = self.s, self.i
        c = s[i]
        if c == "{":
            return self.parse_object()
        if c == "[":
            return self.parse_array()
        if c in "'\"":
            return self.parse_string()
        m = self._NUMBER.match(s, i)
        if m:
            self.i = m.end()
            txt = m.group(0)
            if "x" in txt.lower():
                return int(txt, 16)
            f = float(txt)
            return int(f) if f.is_integer() and "." not in txt and "e" not in txt.lower() else f
        for word, value in (("true", True), ("false", False), ("null", None), ("undefined", None)):
            if s.startswith(word, i):
                self.i = i + len(word)
                return value
        raise ValueError("unexpected token at %d: %r" % (i, s[i:i + 40]))

    def parse_string(self):
        s, quote = self.s, self.s[self.i]
        self.i += 1
        out = []
        i = self.i
        while i < len(s):
            c = s[i]
            if c == "\\":
                nxt = s[i + 1]
                if nxt == "u":
                    out.append(chr(int(s[i + 2:i + 6], 16)))
                    i += 6
                elif nxt == "x":
                    out.append(chr(int(s[i + 2:i + 4], 16)))
                    i += 4
                elif nxt in "\r\n":       # line continuation
                    i += 2
                    if nxt == "\r" and i < len(s) and s[i] == "\n":
                        i += 1
                else:
                    out.append({"n": "\n", "t": "\t", "r": "\r", "b": "\b",
                                "f": "\f", "v": "\v", "0": "\0"}.get(nxt, nxt))
                    i += 2
                continue
            if c == quote:
                self.i = i + 1
                return "".join(out)
            out.append(c)
            i += 1
        raise ValueError("unterminated string")

    def parse_ident(self):
        self._ws()
        m = self._IDENT.match(self.s, self.i)
        if not m:
            raise ValueError("expected identifier at %d: %r" % (self.i, self.s[self.i:self.i + 40]))
        self.i = m.end()
        return m.group(0)

    def parse_object(self):
        self.i += 1  # {
        obj = {}
        while True:
            self._ws()
            if self.s[self.i] == "}":
                self.i += 1
                return obj
            key = self.parse_string() if self.s[self.i] in "'\"" else self.parse_ident()
            self._ws()
            if self.s[self.i] != ":":
                raise ValueError("expected ':' at %d" % self.i)
            self.i += 1
            obj[key] = self.parse_value()
            self._ws()
            if self.s[self.i] == ",":
                self.i += 1
            elif self.s[self.i] == "}":
                self.i += 1
                return obj
            else:
                raise ValueError("expected ',' or '}' at %d: %r" % (self.i, self.s[self.i:self.i + 30]))

    def parse_array(self):
        self.i += 1  # [
        arr = []
        while True:
            self._ws()
            if self.s[self.i] == "]":
                self.i += 1
                return arr
            arr.append(self.parse_value())
            self._ws()
            if self.s[self.i] == ",":
                self.i += 1
            elif self.s[self.i] == "]":
                self.i += 1
                return arr
            else:
                raise ValueError("expected ',' or ']' at %d: %r" % (self.i, self.s[self.i:self.i + 30]))


def parse_places(folder):
    path = ASSETS / folder / "js/places.js"
    if not path.is_file():
        print("  missing", path)
        return []
    text = path.read_text(encoding="utf-8", errors="ignore")
    m = re.search(r"window\.\w*PLACES\w*\s*=\s*\[", text)
    if not m:
        print("  no PLACES array in", path)
        return []
    places = JSLiteralParser(text, m.end() - 1).parse_value()
    out, seen = [], set()
    for p in places:
        pid = p.get("id")
        if not pid or pid in seen or "lat" not in p or "lng" not in p:
            continue
        seen.add(pid)
        facts = []
        for f in p.get("facts", []) or []:
            if isinstance(f, dict) and "k" in f and "v" in f:
                facts.append({"key": str(f["k"]), "value": str(f["v"])})
        out.append({
            "id": pid,
            "name": p.get("name", pid),
            "subtitle": p.get("sub", ""),
            "category": p.get("cat", ""),
            "type": p.get("type", ""),
            "tag": p.get("tag", ""),
            "lat": float(p["lat"]),
            "lon": fold_lon(float(p["lng"])),
            "description": p.get("desc", ""),
            "facts": facts,
            "keywords": p.get("keywords", ""),
            "heroImageUrl": "",
        })
    return out


def import_worlds():
    worlds = []
    for wid, name, accent, radius, grav, dem, mpp in WORLDS:
        locs = parse_places(wid)
        print("%-10s %2d locations" % (name + ":", len(locs)))
        worlds.append({
            "id": wid, "name": name, "accent": accent,
            "radiusKm": radius, "gravityCmS2": grav,
            "demSource": dem, "demTileRoot": "Data/DEM/" + wid,
            "metersPerPixel": mpp, "verticalExaggeration": 1.0,
            "locations": locs,
        })
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "worlds.json").write_text(json.dumps({"worlds": worlds}, indent=1))
    print("wrote", OUT / "worlds.json",
          "(%.1f KB)" % ((OUT / "worlds.json").stat().st_size / 1024))


def import_models():
    rovers = ASSETS / "rovers/index.html"
    if not rovers.is_file():
        print("skip models.json: %s not found (keeping existing)" % rovers)
        return
    html = rovers.read_text(encoding="utf-8", errors="ignore")
    bases = dict(re.findall(r"var ([ALM])='([^']+)'", html))
    drive = {"Ingenuity": False, "LRO": False, "MESSENGER": False, "Cassini": False}
    models = []
    for name, sub, img, var, glb in re.findall(
            r"\{name:'([^']+)',sub:'([^']+)',icon:'[^']*',img:'([^']+)',color:'[^']+',src:([ALM])\+'([^']+)'\}", html):
        mid = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")
        models.append({
            "id": mid, "name": name, "world": "any",
            "glbUrl": bases[var] + glb, "imageUrl": img,
            "meshPath": "/Game/Models/%s.%s" % (mid, mid),
            "scale": 1.0, "groundOffsetCm": 0,
            "canDrive": drive.get(name, True),
        })
    models.append({
        "id": "cassini", "name": "Cassini", "world": "titan",
        "glbUrl": "https://assets.science.nasa.gov/content/dam/science/psd/solar/2023/09/c/Cassini.glb",
        "imageUrl": "", "meshPath": "/Game/Models/cassini.cassini",
        "scale": 1.0, "groundOffsetCm": 0, "canDrive": False,
    })
    (OUT / "models.json").write_text(json.dumps({"models": models}, indent=1))
    print("wrote models.json: %d models" % len(models))


def main():
    print("assets:", ASSETS)
    import_worlds()
    import_models()


if __name__ == "__main__":
    main()
