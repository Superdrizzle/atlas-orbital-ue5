#!/usr/bin/env python3
"""Cut topographic heightmap tiles for the UE5 streamer from a world's
global DEM mosaic (equirectangular GeoTIFF from USGS Astrogeology).

  python3 Scripts/fetch_dem_tiles.py --world mars --lat 18.4447 --lon 77.4508 \
      --dem /path/to/Mars_MGS_MOLA_DEM_mosaic_global_463m.tif --radius-tiles 4

Writes Data/DEM/<world>/<tileX>_<tileY>.f32 (257x257 float32 metres,
row-major north->south) + .json sidecars, tile (0,0) centred on the
location, X east / Y south. The streamer loads tiles around the player
as they move, so fetch a generous radius (or re-run per location).

DEM mosaics (complete orbital scans, USGS Astrogeology / NASA PDS):
  Mars      MGS MOLA DEM mosaic 463 m/px   (mars-terrain repo has this)
  Moon      LRO LOLA DEM 118 m/px
  Mercury   MESSENGER global DEM ~665 m/px
  Venus     Magellan altimetry (coarse; terrain is gentle at this scale)
  Titan     Cassini SAR topography (partial: gaps -> flat, logged)
  Rhea/Enceladus  Cassini ISS DTM mosaics (gaps -> flat, logged)
  Ceres/Vesta     Dawn FC HAMO DTMs
Requires: pip install rasterio numpy   (or GDAL: gdal_translate first)
"""
import argparse, json, math
from pathlib import Path

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--world", required=True)
    ap.add_argument("--lat", type=float, required=True)
    ap.add_argument("--lon", type=float, required=True, help="east-positive")
    ap.add_argument("--dem", required=True, help="equirectangular DEM GeoTIFF")
    ap.add_argument("--tile-size", type=int, default=257)
    ap.add_argument("--radius-tiles", type=int, default=4)
    ap.add_argument("--west-positive", action="store_true",
                    help="DEM longitude is west-positive 0..360 (Titan/Rhea/Enceladus USGS)")
    args = ap.parse_args()

    import numpy as np
    import rasterio
    from rasterio.windows import Window

    out = Path(__file__).resolve().parents[1] / "Data/DEM" / args.world
    out.mkdir(parents=True, exist_ok=True)
    n = args.tile_size

    with rasterio.open(args.dem) as ds:
        # DEM pixel of the location centre.
        lon = args.lon % 360 if args.west_positive else args.lon
        if args.west_positive:
            lon = (360 - (args.lon % 360)) % 360
        row, col = ds.index(lon, args.lat)
        mpp_x = abs(ds.transform.a)  # degrees/px (approx; sidecar records it)
        for ty in range(-args.radius_tiles, args.radius_tiles + 1):
            for tx in range(-args.radius_tiles, args.radius_tiles + 1):
                # Tile (0,0) centred on location; X east, Y south.
                c0 = int(col + tx * (n - 1) - (n - 1) / 2)
                r0 = int(row + ty * (n - 1) - (n - 1) / 2)
                win = Window(c0, r0, n, n)
                data = ds.read(1, window=win, boundless=True,
                               fill_value=ds.nodata if ds.nodata is not None else 0)
                arr = np.asarray(data, dtype=np.float32)
                if ds.nodata is not None:
                    gaps = int((arr == ds.nodata).sum())
                    arr[arr == ds.nodata] = 0.0  # flat, never invented
                else:
                    gaps = 0
                if arr.shape != (n, n):
                    padded = np.zeros((n, n), dtype=np.float32)
                    padded[:arr.shape[0], :arr.shape[1]] = arr
                    arr = padded
                stem = out / f"{tx}_{ty}"
                arr.astype("<f4").tofile(str(stem) + ".f32")
                Path(str(stem) + ".json").write_text(json.dumps({
                    "world": args.world, "tile": [tx, ty], "size": n,
                    "centreLat": args.lat, "centreLon": args.lon,
                    "gapPixelsFlat": gaps,
                    "elevMinM": float(arr.min()), "elevMaxM": float(arr.max()),
                }, indent=1))
                print(stem.name, "elev", float(arr.min()), float(arr.max()),
                      "gaps", gaps)
    print("tiles in", out)

if __name__ == "__main__":
    main()
