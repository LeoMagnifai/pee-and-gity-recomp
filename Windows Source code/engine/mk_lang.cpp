// Dump of the Korean intro lines from the original Korean release: assets/lang/ko_dialog.bin.
// Build: g++ -std=c++17 -I. mk_lang.cpp pg_data.cpp -o mk_lang;  run: ./mk_lang <Korean game folder> <output file>
// Format: "PGKO", 16*3 bytes (colors 0x4B..0x5A of palette 38 in the same units that load_palette gives), then sets 85 and 86:
// u8 sprite count, for each: u8 w, u8 h, w*h color bytes, w*h mask bytes.
#include "pg_data.h"
#include <cstdio>
#include <vector>
using namespace pg;
int main(int c, char** v) {
    if (c < 3) return 2;
    Archive a; if (!a.load(v[1], "FX4")) return 1;
    uint8_t pal[768]; if (!load_palette(v[1], 38, pal)) return 1;
    std::vector<uint8_t> o = {'P', 'G', 'K', 'O'};
    for (int i = 0x4B; i <= 0x5A; i++) for (int k = 0; k < 3; k++) o.push_back(pal[i * 3 + k]);
    for (int set : {85, 86}) {
        SpriteSet s; if (!load_sprite_set(a, set, s)) return 1;
        o.push_back((uint8_t)s.s.size());
        for (auto& p : s.s) { o.push_back((uint8_t)p.w); o.push_back((uint8_t)p.h); o.insert(o.end(), p.px.begin(), p.px.end()); o.insert(o.end(), p.mask.begin(), p.mask.end()); }
    }
    FILE* f = std::fopen(v[2], "wb"); if (!f) return 1; std::fwrite(o.data(), 1, o.size(), f); std::fclose(f);
    std::printf("%zu bytes\n", o.size()); return 0;
}
