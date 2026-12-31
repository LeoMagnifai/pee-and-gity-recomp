// pg_level.h: loading P&G Special level maps (STAGE_n.F + STAGE_n.MAP) and rendering parameters. Description: LEVELS.md.
#pragma once
#include <cstdint>
#include <cstdio>
#include <vector>
#include <string>
namespace pg {
struct Level {
    int cols = 0, rows = 0;                 // always 160 x 12
    std::vector<uint16_t> map;              // rows*cols rows*cols tile numbers, row by row
    std::vector<std::vector<uint8_t>> tiles;// each 16*16 bytes, palette indices (0 is drawn too, there is no transparency)
    uint16_t at(int c, int r) const { return map[r * cols + c]; }
};
static const int TILE = 16;
static const int PALETTE_BASE = 25;         // level n palette = entry (25 + n) in PEE.HSV, 768 bytes, 6 bits per component
static const int MAX_TILES = 0x14d;         // 333, 333, memory allocation limit in 36F8:0001

inline bool load_level(const std::string& dir, int n, Level& L) {
    char p[512];
    std::snprintf(p, sizeof p, "%s/STAGE_%d.F", dir.c_str(), n);
    FILE* f = std::fopen(p, "rb"); if (!f) return false;
    uint16_t cnt; std::fseek(f, 33, SEEK_SET); if (std::fread(&cnt, 2, 1, f) != 1) { std::fclose(f); return false; }
    std::fseek(f, 35, SEEK_SET);
    for (int i = 0; i <= cnt; i++) {
        uint16_t wh[2]; if (std::fread(wh, 2, 2, f) != 2) break;
        std::vector<uint8_t> t(size_t(wh[0]) * wh[1]); if (std::fread(t.data(), 1, t.size(), f) != t.size()) break;
        L.tiles.push_back(std::move(t));      // all tiles are 16x16
    }
    std::fclose(f);
    std::snprintf(p, sizeof p, "%s/STAGE_%d.MAP", dir.c_str(), n);
    f = std::fopen(p, "rb"); if (!f) return false;
    uint16_t h[4]; std::fseek(f, 100, SEEK_SET); if (std::fread(h, 2, 4, f) != 4) { std::fclose(f); return false; }
    L.cols = h[0]; L.rows = h[1];
    L.map.resize(size_t(L.cols) * L.rows);
    std::fseek(f, 256, SEEK_SET);
    size_t got = std::fread(L.map.data(), 2, L.map.size(), f);
    std::fclose(f);
    return got == L.map.size();
}
// Rendering into a 320x200 buffer (as in 36AC:0107): world x of tile c on screen = c*16 - cam_x, y of row r = 4 + r*16 (+ screen shake).
// Columns cam_x/16 + 1 .. +19 are drawn, i.e. the buffer has a 16-pixel left margin.
}
