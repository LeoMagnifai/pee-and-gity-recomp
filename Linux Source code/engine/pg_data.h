// pg_data.h: P&G Special resource loading (DATA.DAT/IND, FX4.DAT/IND, PEE.HSV).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pg {

// Opens a file in the game folder, ignoring file name case (for Linux/macOS). Returns an empty string if not found.
std::string find_file(const std::string& dir, const std::string& name);
bool read_file(const std::string& path, std::vector<uint8_t>& out);

// NAME.DAT + NAME.IND pair: records at u32 offsets from the start of the file (DATA.DAT)
struct Archive {
    std::vector<uint8_t> data;
    std::vector<uint32_t> offs;
    bool load(const std::string& dir, const std::string& base);   // base: "DATA", "FX4", ...
    size_t count() const { return offs.size(); }
    const uint8_t* record(size_t i) const { return data.data() + offs[i]; }
    size_t record_size(size_t i) const { return (i + 1 < offs.size() ? offs[i + 1] : data.size()) - offs[i]; }
};

struct Sprite { int w = 0, h = 0; std::vector<uint8_t> px, mask; };   // mask 1 = opaque pixel
struct SpriteSet { std::vector<Sprite> s; };

// Sprite set from FX4.DAT. Record format: u16 (count-1), then {u8 w, u8 h, u16 BE length, data}; row: repeated {u8 skip, u8 n, n bytes}, row ends with 0xFF.
bool load_sprite_set(const Archive& fx4, int index, SpriteSet& out);

// PEE.HSV palette: 768 bytes per record, 6 bits per component; returns 256*3 RGB bytes 0..255. The palette for level n = 25 + n.
bool load_palette(const std::string& dir, int index, uint8_t rgb[768]);

// Player in a DATA.DAT record: 99-byte header, then the player 1 and 2 structures, 1327 bytes each.
// Records by level 1..7: 1, 21, 25, 28, 26, 29, 30. Sprites: P1 = FX4 set 21, P2 = FX4 set 13.
static const int PLAYER_RECORD[8] = {-1, 1, 21, 25, 28, 26, 29, 30};
static const int PLAYER_STRUCT_SIZE = 1327;
inline const uint8_t* player_struct(const Archive& data, int level, int player) {
    return data.record(PLAYER_RECORD[level]) + 99 + PLAYER_STRUCT_SIZE * player;
}
struct AnimFrame { int sprite; int dx; int dy; };
inline AnimFrame anim_frame(const uint8_t* player_struct, int table_off, int j) {
    const uint8_t* p = player_struct + table_off + 3 * j;
    return { p[0], (int8_t)p[1], (int8_t)p[2] };
}

// Draws a sprite into an 8-bit w*h buffer with clipping; flip mirrors horizontally.
void blit(uint8_t* fb, int fbw, int fbh, const Sprite& s, int x, int y, bool flip);

}
