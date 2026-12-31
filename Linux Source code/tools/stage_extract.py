#!/usr/bin/env python3
"""Render a P&G_SP stage (STAGE_n.F tile set + STAGE_n.MAP tile map) to PNG.

STAGE_n.F   : 32-byte text banner + 0x1A, u16 LE (tile_count - 1) at offset 33, then from
              offset 35 for every tile: u16 width, u16 height, width*height bytes (8-bit
              palette indices; all tiles of STAGE_1 are 16x16).
STAGE_n.MAP : text banner "Family Pro. Map 1.1" + 0x1A, then (mostly editor leftovers) up to
              offset 100, where u16 cols, u16 rows, u16, u16 follow. From offset 256 the tile
              layer: rows x cols u16 LE tile numbers, row-major (loader: fn2EAC_0009).
              Any bytes after the tile layer are a second layer not decoded yet.
Palette: the game loads palette 25+stage_number from PEE.HSV (768 bytes each, 6-bit RGB).

Usage: python3 stage_extract.py STAGE_1.F STAGE_1.MAP PEE.HSV PALETTE_INDEX OUTDIR
"""
import os
import struct
import sys

from PIL import Image


def load_tiles(path):
    d = open(path, "rb").read()
    count = struct.unpack_from("<H", d, 33)[0] + 1
    p = 35
    tiles = []
    for _ in range(count):
        w, h = struct.unpack_from("<HH", d, p)
        p += 4
        tiles.append((w, h, d[p:p + w * h]))
        p += w * h
    return tiles, len(d) - p


def load_map(path):
    m = open(path, "rb").read()
    cols, rows = struct.unpack_from("<HH", m, 100)
    n = cols * rows
    layer = struct.unpack_from("<%dH" % n, m, 256)
    extra = m[256 + 2 * n:]
    return cols, rows, layer, extra


def main():
    f_path, map_path, hsv_path, pidx, out = sys.argv[1:6]
    os.makedirs(out, exist_ok=True)
    pal = [v * 255 // 63 for v in open(hsv_path, "rb").read()[int(pidx) * 768:(int(pidx) + 1) * 768]]
    tiles, leftover = load_tiles(f_path)
    cols, rows, layer, extra = load_map(map_path)
    print("tiles: %d (sizes %s), bytes after last tile: %d" % (
        len(tiles), sorted({(w, h) for w, h, _ in tiles}), leftover))
    print("map: %d cols x %d rows, tile ids %d..%d, extra bytes after tile layer: %d" % (
        cols, rows, min(layer), max(layer), len(extra)))

    # tile sheet
    per = 16
    sheet = Image.new("P", (per * 16, ((len(tiles) + per - 1) // per) * 16), 0)
    sheet.putpalette(pal)
    for i, (w, h, px) in enumerate(tiles):
        t = Image.frombytes("P", (w, h), px)
        sheet.paste(t, ((i % per) * 16, (i // per) * 16))
    sheet.convert("RGB").save(os.path.join(out, "tiles.png"))

    # whole map
    tw, th = tiles[0][0], tiles[0][1]
    img = Image.new("P", (cols * tw, rows * th), 0)
    img.putpalette(pal)
    for r in range(rows):
        for c in range(cols):
            w, h, px = tiles[layer[r * cols + c]]
            img.paste(Image.frombytes("P", (w, h), px), (c * tw, r * th))
    img.convert("RGB").save(os.path.join(out, "map.png"))


if __name__ == "__main__":
    main()
