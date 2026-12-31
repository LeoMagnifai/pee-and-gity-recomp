// Pee & Gity Special: data structures recovered from P&G_SP.EXE (DS-relative layout of the original).
// Sizes and offsets are checked with static_assert. Field names marked (?) are hypotheses.
#pragma once
#include <cstdint>
#include <cstddef>

#pragma pack(push, 1)
struct PgObject {                 // 1507 bytes, 7 slots at DS:0x3F86
  uint8_t  active;                // +0
  uint8_t  state;                 // +1  see ObjState
  int8_t   facing;                // +2  -1 = left, +1 = right (set by hitbox update)
  uint8_t  b3;                    // +3  cleared when slot is freed
  uint8_t  pad4[2];               // +4
  uint8_t  ctr_walk;              // +6  anim counter for state 3
  uint8_t  pad7[2];
  uint8_t  ctr_attackA;           // +9  state 4
  uint8_t  pad10[2];
  uint8_t  ctr_spawn;             // +12 state 0x0F
  uint8_t  pad13[2];
  uint8_t  ctr_attackB;           // +15 state 0x10
  uint8_t  pad16[2];
  uint8_t  ctr_attackC;           // +18 state 0x11
  uint8_t  pad19[1433 - 19];
  int16_t  in_range_far[2];       // +1433 per player: inside wide hit range (?)
  int16_t  unk1437;               // +1437
  int16_t  target;                // +1439 index of the targeted player (0/1)
  int16_t  in_range_near[2];      // +1441 per player: inside attack range (?)
  int16_t  health;                // +1445
  uint8_t  pad1447[1457 - 1447];
  int16_t  type;                  // +1457
  int16_t  tick;                  // +1459 pacing counter (?): 0..5 = pause (state 0x11), above = move
  int16_t  tick_period;           // +1461 counter wraps to 0 when it reaches this
  int16_t  x;                     // +1463
  int16_t  y;                     // +1465 depth lane
  uint8_t  pad1467[1475 - 1467];
  int16_t  box_x1, box_y1, box_x2, box_y2;  // +1475 hit box
  uint8_t  pad1483[1503 - 1483];
  int16_t  y_offset;              // +1503 (subtracted from y for blockers)
  int16_t  wide;                  // +1505 (1 = large sprite/boss hitbox)
};
struct PgPlayer {                 // 1327 bytes, 2 players at DS:0x3474
  uint8_t  active;                // +0
  uint8_t  b1;                    // +1
  uint8_t  state;                 // +2
  int8_t   dir;                   // +3
  uint8_t  pad4[964 - 4];
  int16_t  x;                     // +964
  int16_t  y;                     // +966
  uint8_t  pad968[1327 - 968];
};
#pragma pack(pop)

static_assert(sizeof(PgObject) == 1507, "PgObject size");
static_assert(sizeof(PgPlayer) == 1327, "PgPlayer size");
static_assert(offsetof(PgObject, in_range_far) == 1433, "");
static_assert(offsetof(PgObject, target) == 1439, "");
static_assert(offsetof(PgObject, in_range_near) == 1441, "");
static_assert(offsetof(PgObject, type) == 1457, "");
static_assert(offsetof(PgObject, x) == 1463, "");
static_assert(offsetof(PgObject, box_x1) == 1475, "");
static_assert(offsetof(PgObject, y_offset) == 1503, "");
static_assert(offsetof(PgObject, wide) == 1505, "");
static_assert(offsetof(PgPlayer, x) == 964, "");

enum ObjState : uint8_t {
  ST_IDLE = 0, ST_WALK = 3, ST_ATTACK_A = 4, ST_HIT9 = 9, ST_HIT = 0x0C, ST_DYING = 0x0E,
  ST_SPAWN = 0x0F, ST_ATTACK_B = 0x10, ST_ATTACK_C = 0x11,
};

struct GameState {                // the parts of DS that the AI touches
  PgObject obj[7];
  PgPlayer player[2];
  int16_t  level = 1;             // DS:0x341F, 1..7 (confirmed by playfield clamp code)
  int16_t  camera_x = 0;          // DS:0x26EE
};

// Hooks implemented by the platform layer
void play_sound(int n);
