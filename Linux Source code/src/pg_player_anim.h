// Player animation layout recovered from 2260:1D94 (draw) and 1A60:6F3B (end-of-animation handler).
// Every state has: a frame counter byte inside PgPlayer and a table of 3-byte records
//   { sprite_frame, unknown (x offset?), y_offset }  at PgPlayer + table_off + 3*counter.
// Blit call (30E2/3047:0257): blit(x = player.screen_x - camera, y = player.screen_y + y_offset,
//   fx4_slot = player_index + 2, frame = sprite_frame, flip = player.dir).
// The tables are NOT in the EXE: they come from DATA.DAT (record per level: 99-byte header,
// then PgPlayer for P1 and P2, 1327 bytes each). Record per level: 1,21,25,28,26,29,30.
// Records are { u8 frame; s8 dx; s8 dy }. Entry 0 is a placeholder, the counter starts at 1.
// FX4 slot 2 (player 1) = set 21, slot 3 (player 2) = set 13. Sets 27/31 = mech-suit form.
// dx (byte 1) is movement per tick times facing; only frame (byte 0) and dy (byte 2) are drawn. Palette = 25 + level.
#pragma once
#include <cstdint>
struct PlayerAnimState {
  uint8_t  state;       // PgPlayer.state
  uint16_t counter_off; // offset of the frame counter byte in PgPlayer
  uint16_t table_off;   // offset of the 3-byte record table in PgPlayer
  uint8_t  length;      // counter wraps / animation ends at this value (from 6F3B; verify)
  const char* guess;    // working name
};
static const PlayerAnimState kPlayerAnim[] = {
  { 0x00,    4,   32,  0, "idle"                 },
  { 0x01,    6,   71,  5, "walk"                 },
  { 0x02,    9,   86,  6, "run/start"            },
  { 0x03,    5,   50,  7, "walk2 / attack start" },
  { 0x05,   12,  290, 10, "unknown 5"            },
  { 0x07,   13,  320, 10, "unknown 7 (drawn twice, x-9)" },
  { 0x08,   28,  410,  5, "unknown 8"            },
  { 0x09,   16,  425,  5, "hit reaction A"       },
  { 0x0A,   17,  440,  5, "hit reaction B"       },
  { 0x0C,   19,  455, 10, "knocked down 1"       },
  { 0x0D,   20,  485, 10, "knocked down 2"       },
  { 0x0E,   21,  515, 10, "knocked down 3"       },
  { 0x0F,   23,  104, 20, "special (3 sprites)"  },
  { 0x10,   26,  194, 12, "attack/jump 1"        },
  { 0x11,   27,  230, 12, "attack/jump 2"        },
  { 0x12,   22,  164,  5, "unknown 0x12"         },
  { 0x13,   29,  179,  5, "unknown 0x13"         },
  { 0x19,   10,  350, 10, "unknown 0x19"         },
  { 0x1A,   11,  380, 10, "unknown 0x1A"         },
  { 0x28, 1251, 1267, 20, "unknown 0x28"         },
  { 0x29, 1250, 1252,  3, "unknown 0x29"         },
};
// States with no sprite table (draw only the tail via 2260:0823): 4, 6, 0x0B, 0x14-0x18, 0x1B-0x27.
