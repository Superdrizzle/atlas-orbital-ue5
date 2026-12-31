#!/usr/bin/env python3
"""Cut topographic heightmap tiles for the UE5 streamer from a world's
global DEM mosaic (GeoTIFF from USGS Astrogeology, local file or URL).

  python3 Scripts/fetch_dem_tiles.py --world mars --lat 18.4447 --lon 77.4508 \
      --dem https://asc-pds-services.s3.us-west-2.amazonaws.com/mosaic/Mars_MGS_MOLA_DEM_mosaic_463m.tif \
      --radius-tiles 2

Writes Content/Data/DEM/<world>/<tileX>_<tileY>.f32 (tile-size x tile-size,
little-endian float32, metres, row-major north->south) + .json sidecars.
Tile (0,0) is centred on the selected location (the location pixel is the
centre sample of the tile), X runs east and Y runs south. The UE streamer
(ATopoTileStreamer) uses the same convention.

Both geographic (degrees) and projected equirectangular (metres, as used by
the USGS MOLA global mosaic) rasters are handled. A URL is read through
GDAL /vsicurl so only the needed windows are downloaded.

DEM mosaics (complete orbital scans, USGS Astrogeology / NASA PDS):
  Mars      MGS MOLA DEM mosaic 463 m/px
  Moon      LRO LOLA DEM 118 m/px
  Mercury   MESSENGER global DEM ~665 m/px
  Venus     Magellan altimetry (coarse; terrain is gentle at this scale)
  Titan     Cassini SAR topography (partial: gaps -> flat, logged)
  Rhea/Enceladus  Cassini ISS DTM mosaics (gaps -> flat, logged)
  Ceres/Vesta     Dawn FC HAMO DTMs
Requires: pip install rasterio numpy   (or GDAL: gdal_translate first)
"""
import argparse
import json
import math
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT_ROOT = ROOT / "Content" / "Data" / "DEM"


def fold_lon(lon):
    while lon > 180:
        lon -= 360
    while lon <= -180:
        lon += 360
    return lon


def open_dem(source):
    import rasterio
    if re.match(r"^https?://", source):
        source = "/vsicurl/" + source
    return rasterio.open(source)


def latlon_to_pixel(ds, lat, lon, west_positive):
    """Pixel (col, row) of a planetographic lat/lon on either a geographic
    (degrees) or projected equirectangular (metres) equirectangular raster."""
    lon = fold_lon(lon)
    if ds.crs is not None and ds.crs.is_geographic:
        # Geographic rasters are indexed in degrees. Some USGS products store
        # longitudes west-positive (0..360 going west); --west-positive says so.
        lookup = -lon if west_positive else lon
        col, row = ds.index(lookup, lat)
        return int(round(col)), int(round(row))

    wkt = ds.crs.to_wkt() if ds.crs is not None else ""
    if "Equirectangular" not in wkt:
        raise SystemExit("Unsupported DEM CRS (expected geographic or equirectangular):\n" + wkt)
    m = re.search(r'SPHEROID\["[^"]*",\s*([0-9.eE+-]+)', wkt)
    if not m:
        raise SystemExit("Could not read the sphere radius from the DEM CRS:\n" + wkt)
    radius_m = float(m.group(1))
    m = re.search(r'PARAMETER\["central_meridian",\s*([0-9.eE+-]+)', wkt)
    lon0 = float(m.group(1)) if m else 0.0
    lon_for_x = -lon if west_positive else lon
    x = math.radians(lon_for_x - lon0) * radius_m
    y = math.radians(lat) * radius_m
    col, row = (~ds.transform) * (x, y)
    return int(round(col)), int(round(row))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--world", required=True, help="world id, e.g. mars")
    ap.add_argument("--lat", type=float, required=True, help="planetographic latitude")
    ap.add_argument("--lon", type=float, required=True, help="east-positive longitude")
    ap.add_argument("--dem", required=True, help="equirectangular DEM GeoTIFF path or http(s) URL")
    ap.add_argument("--tile-size", type=int, default=257)
    ap.add_argument("--radius-tiles", type=int, default=4,
                    help="tiles in each direction; 2 = 5x5 block")
    ap.add_argument("--west-positive", action="store_true",
                    help="DEM longitude is west-positive (0..360 going west)")
    ap.add_argument("--source", default="", help="credit line stored in sidecars")
    args = ap.parse_args()

    if args.tile_size % 2 == 0:
        ap.error("--tile-size must be odd (the tile centre is a sample)")

    import numpy as np
    from rasterio.windows import Window

    out = OUT_ROOT / args.world
    out.mkdir(parents=True, exist_ok=True)
    n = args.tile_size
    half = (n - 1) // 2

    with open_dem(args.dem) as ds:
        col, row = latlon_to_pixel(ds, args.lat, args.lon, args.west_positive)
        if not (0 <= col < ds.width and 0 <= row < ds.height):
            raise SystemExit(
                "location pixel (%d, %d) is outside the DEM (%d x %d) - wrong DEM or lon sign?"
                % (col, row, ds.width, ds.height))
        nodata = ds.nodata
        if ds.crs is not None and ds.crs.is_projected:
            mpp = abs(ds.transform.a)
        else:
            mpp = abs(ds.transform.a) * 111320.0 * max(math.cos(math.radians(args.lat)), 1e-3)
        print("location pixel col=%d row=%d  approx %.1f m/px  size %dx%d"
              % (col, row, mpp, ds.width, ds.height))

        for ty in range(-args.radius_tiles, args.radius_tiles + 1):
            for tx in range(-args.radius_tiles, args.radius_tiles + 1):
                # Tile (0,0) is centred on the location; X east, Y south.
                c0 = col + tx * (n - 1) - half
                r0 = row + ty * (n - 1) - half
                win = Window(c0, r0, n, n)
                fill = float(nodata) if nodata is not None else 0.0
                data = ds.read(1, window=win, boundless=True, fill_value=fill)
                arr = np.asarray(data, dtype=np.float32)
                gaps = int((~np.isfinite(arr)).sum())
                if nodata is not None:
                    gaps = int(((arr == np.float32(nodata)) | ~np.isfinite(arr)).sum())
                    arr[arr == np.float32(nodata)] = 0.0
                arr[~np.isfinite(arr)] = 0.0  # flat, never invented
                if arr.shape != (n, n):
                    padded = np.zeros((n, n), dtype=np.float32)
                    padded[:arr.shape[0], :arr.shape[1]] = arr
                    arr = padded
                stem = out / ("%d_%d" % (tx, ty))
                arr.astype("<f4").tofile(str(stem) + ".f32")
                sidecar = {
                    "world": args.world, "tile": [tx, ty], "size": n,
                    "centreLat": args.lat, "centreLon": fold_lon(args.lon),
                    "metersPerPixel": round(mpp, 2),
                    "gapPixelsFlat": gaps,
                    "elevMinM": float(arr.min()), "elevMaxM": float(arr.max()),
                }
                if args.source:
                    sidecar["source"] = args.source
                Path(str(stem) + ".json").write_text(json.dumps(sidecar, indent=1))
                print("%-10s elev %8.0f .. %8.0f m   gaps %d"
                      % (stem.name, float(arr.min()), float(arr.max()), gaps))
    print("tiles in", out)


if __name__ == "__main__":
    main()
