#pragma once
#include <stdint.h>
// Items: DATA.DAT record 32, 99-byte header + 7 * 0x90
#pragma pack(push,1)
struct PgItem {            // 0x90 bytes
  int16_t state;           // 0 arc, 1 on the ground, 3 dropped weapon, 4 empty
  int16_t x, y, dir;       // +2,+4,+6
  int16_t type;            // +8: 6 weapon, 0 apple, -3 cake, -1 charge, -2 food
  int16_t value;           // +10
  int16_t arcStep;         // +12
  uint8_t raw[0x90-14];
};
#pragma pack(pop)
static_assert(sizeof(PgItem)==0x90,"size");
struct PgProjectile { int active, x, y, dir, speed /*20*/, damage /*20*/, type; };
